#include "i2c_irq.h"
#include "eventos.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

#define HW        (i2c_get_hw(i2c0))
#define COLA_CAP  8u                    /* potencia de 2 */
#define COLA_MASK (COLA_CAP - 1u)

#define MASCARA_TRANS  (I2C_IC_INTR_MASK_M_TX_EMPTY_BITS | I2C_IC_INTR_MASK_M_RX_FULL_BITS | \
                        I2C_IC_INTR_MASK_M_STOP_DET_BITS | I2C_IC_INTR_MASK_M_TX_ABRT_BITS)

/* Cola y transaccion en curso: solo las toca el ciclo principal */
static i2c_trans_t cola[COLA_CAP];
static uint8_t     c_head, c_tail;
static i2c_trans_t actual;
static bool        ocupado;
static alarm_id_t  alarma;
static uint32_t    secuencia;
static uint32_t    timeouts, perdidas;

/* Progreso de la transaccion (lo mueve la ISR, lo lee el ciclo principal) */
static volatile uint16_t        idx_cmd;
static volatile uint16_t        rx_rec;
static volatile bool            stop_visto;
static volatile bool            abortada;
static volatile bool            terminada;
static volatile i2c_resultado_t resultado;
static volatile uint32_t        plazo_de;

/* ISR: mueve un byte por llamada, reconoce y avisa. No espera nada. */
static void i2c0_isr(void) {
    uint32_t st = HW->intr_stat;

    if (st & I2C_IC_INTR_STAT_R_TX_ABRT_BITS) {
        (void)HW->clr_tx_abrt;
        abortada = true;
        HW->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS;   /* no se envia mas */
    }

    if ((st & I2C_IC_INTR_STAT_R_TX_EMPTY_BITS) && !abortada) {
        uint16_t total = (uint16_t)(actual.n_esc + actual.n_lec);
        uint32_t palabra;
        if (idx_cmd < actual.n_esc) {
            palabra = actual.esc[idx_cmd];                      /* byte a escribir */
        } else {
            palabra = I2C_IC_DATA_CMD_CMD_BITS;                 /* orden de lectura */
            if (idx_cmd == actual.n_esc && actual.n_esc != 0) {
                palabra |= I2C_IC_DATA_CMD_RESTART_BITS;        /* pasa de escribir a leer */
            }
        }
        if (idx_cmd == (uint16_t)(total - 1u)) {
            palabra |= I2C_IC_DATA_CMD_STOP_BITS;               /* ultima palabra: STOP */
        }
        HW->data_cmd = palabra;
        idx_cmd++;
        if (idx_cmd == total) {
            HW->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS; /* todo enviado */
        }
    }

    if (st & I2C_IC_INTR_STAT_R_RX_FULL_BITS) {
        uint8_t dato = (uint8_t)HW->data_cmd;
        if (rx_rec < actual.n_lec) {
            actual.lec[rx_rec] = dato;
            rx_rec++;
        }
    }

    if (st & I2C_IC_INTR_STAT_R_STOP_DET_BITS) {
        (void)HW->clr_stop_det;
        stop_visto = true;
    }

    /* La transaccion termina cuando llega el STOP (con exito o con aborto) */
    if (!terminada && stop_visto && (abortada || rx_rec == actual.n_lec)) {
        HW->intr_mask = 0;
        if (!abortada) {
            resultado = I2C_OK;
        } else if (HW->tx_abrt_source & (I2C_IC_TX_ABRT_SOURCE_ABRT_7B_ADDR_NOACK_BITS |
                                         I2C_IC_TX_ABRT_SOURCE_ABRT_TXDATA_NOACK_BITS)) {
            resultado = I2C_NACK;
        } else {
            resultado = I2C_ERROR;
        }
        terminada = true;
        eventos_publicar(EV_I2C0);
    }
}

/* Se agoto el plazo (IRQ de alarma): solo avisa. */
static int64_t plazo_cb(alarm_id_t id, void *dato) {
    (void)id;
    plazo_de = (uint32_t)(uintptr_t)dato;
    eventos_publicar(EV_I2C_PLAZO);
    return 0;
}

/* Arranca la transaccion que esta al frente de la cola. Solo con el bus libre. */
static void arrancar(void) {
    actual = cola[c_tail];
    c_tail = (uint8_t)((c_tail + 1u) & COLA_MASK);

    HW->enable = 0;
    HW->tar = actual.dir;
    HW->enable = 1;
    (void)HW->clr_tx_abrt;
    (void)HW->clr_stop_det;

    idx_cmd = 0;
    rx_rec = 0;
    stop_visto = false;
    abortada = false;
    terminada = false;
    secuencia++;
    alarma = add_alarm_in_ms(I2C_TIMEOUT_MS, plazo_cb, (void *)(uintptr_t)secuencia, true);
    ocupado = true;
    HW->intr_mask = MASCARA_TRANS;                      /* al final: la ISR ya puede actuar */
}

static void finalizar(i2c_resultado_t res) {
    i2c_trans_t t = actual;
    ocupado = false;
    if (t.fin) t.fin(t.ctx, res);                       /* puede encolar la siguiente */
}

void i2c_irq_init(void) {
    i2c_init(i2c0, I2C_FREC_HZ);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);
    HW->intr_mask = 0;
    irq_set_exclusive_handler(I2C0_IRQ, i2c0_isr);
    irq_set_enabled(I2C0_IRQ, true);
}

bool i2c_irq_encolar(const i2c_trans_t *t) {
    uint8_t siguiente = (uint8_t)((c_head + 1u) & COLA_MASK);
    if (siguiente == c_tail || (t->n_esc + t->n_lec) == 0) {
        perdidas++;
        return false;
    }
    cola[c_head] = *t;
    c_head = siguiente;
    eventos_publicar(EV_I2C0);                          /* para que el ciclo la arranque */
    return true;
}

void i2c_irq_paso(uint32_t ev) {
    if (ocupado) {
        if (terminada) {
            cancel_alarm(alarma);
            finalizar(resultado);
        } else if ((ev & EV_I2C_PLAZO) && plazo_de == secuencia) {
            HW->intr_mask = 0;                          /* se reinicia el controlador */
            HW->enable = 0;
            HW->enable = 1;
            timeouts++;
            finalizar(I2C_ERROR);
        }
    }
    if (!ocupado && c_head != c_tail) {
        arrancar();
    }
}

uint32_t i2c_irq_timeouts(void) { return timeouts; }
uint32_t i2c_irq_perdidas(void) { return perdidas; }
