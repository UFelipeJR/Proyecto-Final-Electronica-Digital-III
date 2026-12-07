#include "i2c_scan.h"
#include "eventos.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

typedef struct {
    i2c_inst_t *i2c;
    uint8_t     sda, scl;
    uint32_t    frec;
    uint        irq;
    uint32_t    evento;
} bus_cfg_t;

static const bus_cfg_t cfg[SCAN_BUSES] = {
    { i2c0, SCAN_I2C0_SDA, SCAN_I2C0_SCL, SCAN_I2C0_HZ, I2C0_IRQ, EV_I2C0 },
    { i2c1, SCAN_I2C1_SDA, SCAN_I2C1_SCL, SCAN_I2C1_HZ, I2C1_IRQ, EV_I2C1 },
};

#define HW(b)  (i2c_get_hw(cfg[(b)].i2c))

typedef enum { E_LIBRE, E_ESPERA } estado_t;

static estado_t   estado = E_LIBRE;
static uint8_t    bus_actual;
static uint8_t    dir_actual;
static uint8_t    total[SCAN_BUSES];
static alarm_id_t alarma;
static uint32_t   secuencia;           /* identifica el sondeo en curso */
static uint8_t    fase;                /* 0 = sondeo de lectura, 1 = sondeo de escritura */

/* Lo escribe la ISR, lo lee el ciclo principal (solo un bus sondea a la vez) */
static volatile bool     isr_listo;
static volatile bool     isr_abort;    /* hubo NACK en este sondeo */
static volatile bool     isr_ack;
static volatile uint32_t isr_causa;    /* tx_abrt_source del aborto */
static volatile uint32_t plazo_de;     /* secuencia del plazo que vencio */

/* ISR comun: reconoce y guarda. El sondeo termina solo cuando llega el STOP
   (con ACK o con NACK), asi el bus queda libre antes del siguiente sondeo. */
static void isr_comun(uint8_t b) {
    i2c_hw_t *hw = HW(b);
    uint32_t st = hw->intr_stat;

    if (st & I2C_IC_INTR_STAT_R_TX_ABRT_BITS) {          /* NACK: se anota */
        isr_causa = hw->tx_abrt_source;                  /* antes de limpiarlo */
        (void)hw->clr_tx_abrt;
        isr_abort = true;
    }
    if (st & I2C_IC_INTR_STAT_R_STOP_DET_BITS) {         /* fin de la transaccion */
        (void)hw->clr_stop_det;
        if (hw->rxflr) (void)hw->data_cmd;               /* saca el byte leido */
        /* ACK de direccion: sin aborto, o aborto solo porque el dispositivo
           rechazo el dato (la direccion si contesto). */
        isr_ack = !isr_abort ||
                  (!(isr_causa & I2C_IC_TX_ABRT_SOURCE_ABRT_7B_ADDR_NOACK_BITS) &&
                    (isr_causa & I2C_IC_TX_ABRT_SOURCE_ABRT_TXDATA_NOACK_BITS));
        hw->intr_mask = 0;                               /* nada mas que atender */
        isr_listo = true;
        eventos_publicar(cfg[b].evento);
    }
}

static void i2c0_isr(void) { isr_comun(0); }
static void i2c1_isr(void) { isr_comun(1); }

/* Se agoto el plazo (IRQ de alarma): solo avisa. */
static int64_t plazo_cb(alarm_id_t id, void *dato) {
    (void)id;
    plazo_de = (uint32_t)(uintptr_t)dato;
    eventos_publicar(EV_I2C_PLAZO);
    return 0;                                            /* no se repite */
}

/* Lanza un sondeo a la direccion dada: fase 0 = lectura de 1 byte, fase 1 = escritura
   de 1 byte (como el escaner de Arduino). No espera el resultado. */
static void sondear(uint8_t b, uint8_t dir, uint8_t f) {
    i2c_hw_t *hw = HW(b);
    hw->enable = 0;
    hw->tar = dir;
    hw->enable = 1;
    (void)hw->clr_tx_abrt;
    (void)hw->clr_stop_det;

    isr_listo = false;
    isr_abort = false;
    isr_causa = 0;
    secuencia++;
    hw->intr_mask = I2C_IC_INTR_MASK_M_TX_ABRT_BITS | I2C_IC_INTR_MASK_M_STOP_DET_BITS;
    if (f == 0) hw->data_cmd = I2C_IC_DATA_CMD_CMD_BITS | I2C_IC_DATA_CMD_STOP_BITS;  /* lectura + STOP */
    else        hw->data_cmd = I2C_IC_DATA_CMD_STOP_BITS;                             /* escritura de 0x00 + STOP */

    alarma = add_alarm_in_ms(SCAN_PLAZO_MS, plazo_cb, (void *)(uintptr_t)secuencia, true);
    estado = E_ESPERA;
}

void i2c_scan_init(void) {
    i2c_init(i2c0, cfg[0].frec);
    gpio_set_function(cfg[0].sda, GPIO_FUNC_I2C);
    gpio_set_function(cfg[0].scl, GPIO_FUNC_I2C);
    gpio_pull_up(cfg[0].sda);
    gpio_pull_up(cfg[0].scl);
    HW(0)->intr_mask = 0;
    irq_set_exclusive_handler(cfg[0].irq, i2c0_isr);
    irq_set_enabled(cfg[0].irq, true);

    i2c_init(i2c1, cfg[1].frec);
    gpio_set_function(cfg[1].sda, GPIO_FUNC_I2C);
    gpio_set_function(cfg[1].scl, GPIO_FUNC_I2C);
    gpio_pull_up(cfg[1].sda);
    gpio_pull_up(cfg[1].scl);
    HW(1)->intr_mask = 0;
    irq_set_exclusive_handler(cfg[1].irq, i2c1_isr);
    irq_set_enabled(cfg[1].irq, true);
}

bool i2c_scan_paso(uint32_t ev, uint8_t *bus, uint8_t *encontrada, bool *solo_escritura) {
    *encontrada = 0;
    *solo_escritura = false;
    *bus = bus_actual;

    if ((ev & EV_ESCANEO) && estado == E_LIBRE) {
        total[0] = 0;
        total[1] = 0;
        bus_actual = 0;
        dir_actual = SCAN_DIR_MIN;
        fase = 0;
        sondear(bus_actual, dir_actual, fase);
        return false;
    }
    if (estado != E_ESPERA) return false;

    bool resuelto = false;
    bool ack = false;
    if (isr_listo) {                                     /* respondio la ISR */
        resuelto = true;
        ack = isr_ack;
        cancel_alarm(alarma);
    } else if ((ev & EV_I2C_PLAZO) && plazo_de == secuencia) {   /* se agoto el plazo */
        resuelto = true;
        HW(bus_actual)->intr_mask = 0;
    }
    if (!resuelto) return false;

    if (ack) {
        total[bus_actual]++;
        *encontrada = dir_actual;
        *solo_escritura = (fase == 1);                   /* no contesto a la lectura */
    } else if (fase == 0) {                              /* la lectura no contesto: probar escritura */
        fase = 1;
        sondear(bus_actual, dir_actual, fase);
        return false;
    }
    fase = 0;
    if (dir_actual >= SCAN_DIR_MAX) {
        if (bus_actual + 1u >= SCAN_BUSES) {             /* terminaron los dos buses */
            estado = E_LIBRE;
            return true;
        }
        bus_actual++;                                    /* pasa a I2C1 */
        dir_actual = SCAN_DIR_MIN;
    } else {
        dir_actual++;
    }
    sondear(bus_actual, dir_actual, fase);
    return false;
}

uint8_t i2c_scan_total(uint8_t bus) { return total[bus]; }
