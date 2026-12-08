#include "max30102.h"
#include "i2c_irq.h"
#include "eventos.h"
#include "config.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/structs/sio.h"
#include "pico/time.h"

#define PART_ID_ESPERADO  0x15u
#define RESET_ESPERA_MS   10u
#define INT_MASK          (1u << MAX_INT_PIN)

#define REG_INT_STATUS_1  0x00u      /* leerlo limpia las interrupciones */
#define REG_FIFO_DATA     0x07u
#define REG_MODE_CONFIG   0x09u
#define REG_PART_ID       0xFFu
#define BYTES_MUESTRA     6u
#define FIFO_MUESTRAS     32u

/* Tabla de configuracion: una transaccion por entrada. El modo (que arranca la
   medicion) va al final. LED1 = rojo, LED2 = infrarrojo. */
typedef struct { uint8_t reg, val; } cfg_t;
static const cfg_t tabla_cfg[] = {
    {0x02, 0x80},   /* INT_ENABLE_1: A_FULL */
    {0x03, 0x00},   /* INT_ENABLE_2: ninguna */
    {0x04, 0x00},   /* FIFO_WR_PTR */
    {0x05, 0x00},   /* OVF_COUNTER */
    {0x06, 0x00},   /* FIFO_RD_PTR */
    {0x08, 0x0F},   /* FIFO_CONFIG: sin promedio, aviso con 17 muestras */
    {0x0A, 0x27},   /* SPO2_CONFIG: 4096 nA, 100 sps, pulso 411 us (18 bits) */
    {0x0C, 0x1F},   /* LED1_PA (rojo) */
    {0x0D, 0x1F},   /* LED2_PA (infrarrojo) */
    {REG_MODE_CONFIG, 0x03}    /* modo SpO2 (rojo + infrarrojo): empieza a medir */
};
#define N_CFG  (sizeof(tabla_cfg) / sizeof(tabla_cfg[0]))

static max_estado_t estado = MAX_APAGADO;
static uint8_t  idx_cfg;
static uint8_t  id_leido;
static uint8_t  estado_raw[7];                         /* registros 0x00 a 0x06 */
static uint8_t  fifo_raw[FIFO_MUESTRAS * BYTES_MUESTRA];
static uint8_t  n_muestras;
static uint8_t  idx_muestra;
static bool     leyendo;       /* hay una lectura del FIFO en curso */
static bool     procesando;    /* quedan muestras del lote por procesar */
static uint32_t lotes, perdidas_fifo, errores;

/* ISR de INT (handler por mascara: no choca con el encoder ni el BMI160). Reconoce y avisa. */
static void int_isr(void) {
    uint32_t ev = gpio_get_irq_event_mask(MAX_INT_PIN);
    if (ev == 0) return;                      /* la interrupcion era de otro pin */
    gpio_acknowledge_irq(MAX_INT_PIN, ev);
    eventos_publicar(EV_MAX_INT);
}

bool max30102_int_activo(void) { return (sio_hw->gpio_in & INT_MASK) == 0; }

/* Si INT sigue en bajo no habra flanco nuevo: se avisa a mano. */
static void revisar_int(void) {
    if (max30102_int_activo()) eventos_publicar(EV_MAX_INT);
}

/* ---------- Ayudas para pedir transacciones ---------- */
static void fallar(void) { estado = MAX_FALLO; }

static void pedir_escritura(uint8_t reg, uint8_t val, i2c_fin_t fin) {
    i2c_trans_t t = { .dir = MAX_ADDR, .n_esc = 2, .n_lec = 0,
                      .esc = { reg, val }, .lec = 0, .fin = fin, .ctx = 0 };
    if (!i2c_irq_encolar(&t)) fallar();
}

static void pedir_lectura(uint8_t reg, uint16_t n, uint8_t *dst, i2c_fin_t fin) {
    i2c_trans_t t = { .dir = MAX_ADDR, .n_esc = 1, .n_lec = n,
                      .esc = { reg }, .lec = dst, .fin = fin, .ctx = 0 };
    if (!i2c_irq_encolar(&t)) fallar();
}

/* ---------- Secuencia de arranque (cada fin dispara el paso siguiente) ---------- */
static void fin_limpia(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    if (r != I2C_OK) { fallar(); return; }
    estado = MAX_LISTO;
    revisar_int();
}

static void fin_cfg(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    if (r != I2C_OK) { fallar(); return; }
    idx_cfg++;
    if (idx_cfg < N_CFG) {
        pedir_escritura(tabla_cfg[idx_cfg].reg, tabla_cfg[idx_cfg].val, fin_cfg);
    } else {
        estado = MAX_LIMPIA;
        pedir_lectura(REG_INT_STATUS_1, sizeof estado_raw, estado_raw, fin_limpia);
    }
}

static int64_t espera_cb(alarm_id_t id, void *dato) {
    (void)id; (void)dato;
    eventos_publicar(EV_MAX_TIMER);
    return 0;
}

static void fin_reset(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    if (r != I2C_OK) { fallar(); return; }
    estado = MAX_ESPERA;
    add_alarm_in_ms(RESET_ESPERA_MS, espera_cb, NULL, true);
}

static void fin_id(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    if (r != I2C_OK || id_leido != PART_ID_ESPERADO) { fallar(); return; }
    estado = MAX_RESET;
    pedir_escritura(REG_MODE_CONFIG, 0x40, fin_reset);          /* reset */
}

/* ---------- Lectura en operacion: estado -> FIFO -> muestras ---------- */
static void fin_fifo(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    leyendo = false;
    if (r != I2C_OK) { errores++; return; }
    lotes++;
    idx_muestra = 0;
    procesando = true;
    eventos_publicar(EV_MAX_MUESTRA);
}

static void fin_estado(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    if (r != I2C_OK) { leyendo = false; errores++; return; }

    uint8_t ovf = estado_raw[5];
    uint8_t wr  = estado_raw[4] & 0x1Fu;
    uint8_t rd  = estado_raw[6] & 0x1Fu;
    uint8_t n   = (uint8_t)((wr - rd) & 0x1Fu);
    if (ovf != 0) {                       /* el FIFO se lleno: hubo perdida */
        n = FIFO_MUESTRAS;
        perdidas_fifo += ovf;
    }
    if (n == 0) { leyendo = false; return; }

    n_muestras = n;
    pedir_lectura(REG_FIFO_DATA, (uint16_t)(n * BYTES_MUESTRA), fifo_raw, fin_fifo);
}

/* ---------- Interfaz ---------- */
void max30102_iniciar(void) {
    gpio_init(MAX_INT_PIN);
    gpio_set_dir(MAX_INT_PIN, GPIO_IN);
    gpio_pull_up(MAX_INT_PIN);
    gpio_add_raw_irq_handler_masked(INT_MASK, int_isr);
    gpio_set_irq_enabled(MAX_INT_PIN, GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

    estado = MAX_ID;
    pedir_lectura(REG_PART_ID, 1, &id_leido, fin_id);
}

void max30102_paso(uint32_t ev) {
    if ((ev & EV_MAX_TIMER) && estado == MAX_ESPERA) {
        estado = MAX_CONFIG;
        idx_cfg = 0;
        pedir_escritura(tabla_cfg[0].reg, tabla_cfg[0].val, fin_cfg);
    }
    if ((ev & EV_MAX_INT) && estado == MAX_LISTO && !leyendo && !procesando) {
        leyendo = true;
        pedir_lectura(REG_INT_STATUS_1, sizeof estado_raw, estado_raw, fin_estado);
    }
}

static void fin_apagado(void *ctx, i2c_resultado_t r) {
    (void)ctx;
    (void)r;
}

void max30102_apagar(void) {
    estado = MAX_APAGADO;                       /* ya no atiende INT ni entrega muestras */
    pedir_escritura(REG_MODE_CONFIG, 0x80, fin_apagado);    /* SHDN: los LEDs y el ADC se apagan */
}

bool max30102_muestra(uint32_t *red, uint32_t *ir) {
    if (!procesando) return false;

    const uint8_t *p = &fifo_raw[idx_muestra * BYTES_MUESTRA];
    *red = (((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2]) & 0x3FFFFu;
    *ir  = (((uint32_t)p[3] << 16) | ((uint32_t)p[4] << 8) | p[5]) & 0x3FFFFu;

    idx_muestra++;
    if (idx_muestra >= n_muestras) {
        procesando = false;
        revisar_int();                   /* llego otro aviso mientras se procesaba? */
    } else {
        eventos_publicar(EV_MAX_MUESTRA);
    }
    return true;
}

max_estado_t max30102_estado(void)        { return estado; }
uint8_t      max30102_part_id(void)       { return id_leido; }
uint32_t     max30102_lotes(void)         { return lotes; }
uint32_t     max30102_fifo_perdidas(void) { return perdidas_fifo; }
uint32_t     max30102_errores(void)       { return errores; }
