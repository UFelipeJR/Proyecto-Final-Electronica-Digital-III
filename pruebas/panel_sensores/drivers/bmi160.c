/**
 * \file    bmi160.c
 * \brief   Implementación del driver del BMI160.
 */
#include "bmi160.h"
#include "config.h"
#include "eventos.h"
#include "i2c_irq.h"
#include "pico/time.h"
#include "hardware/timer.h"
#include "caminata/buffer.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"

#define REG_CMD          0x7Eu
#define REG_PMU_STATUS   0x03u
#define PMU_ACC_MASK     0x30u   ///< Bits del estado del acelerómetro
#define PMU_ACC_NORMAL   0x10u   ///< 01 = modo normal
#define CMD_ACC_NORMAL   0x11u

typedef struct { uint8_t reg; uint8_t val; } imu_cfg_t;

static const imu_cfg_t tabla_cfg[] = {
    {0x40, 0x27},  // ACC_CONF: 50 Hz, filtro normal
    {0x41, 0x05},  // ACC_RANGE: ±4 g
    {0x46, (IMU_FRAMES_WM * 6u) / 4u},  // FIFO_CONFIG_0: watermark en bloques de 4 bytes
    {0x47, 0x40},  // FIFO_CONFIG_1: solo acelerómetro, sin cabeceras
    {0x7E, 0xB0},  // CMD: vaciar la FIFO
    {0x53, 0x0A},  // INT_OUT_CTRL: INT1 salida, push-pull, activo en alto, por nivel
    {0x56, 0x40},  // INT_MAP_1: watermark de la FIFO va a INT1
    {0x51, 0x40},  // INT_EN_1: habilita ese evento
};
#define N_CFG   (sizeof(tabla_cfg) / sizeof(tabla_cfg[0]))

static imu_estado_t estado = IMU_APAGADA;
static uint8_t      idx_cfg;        ///< Fila de la tabla que se está escribiendo
static uint         alarma_imu;     ///< Alarma de hardware de la espera de arranque

#define REG_FIFO_DATA   0x24u

#define REG_FIFO_LENGTH   0x22u                       ///< Bytes en la FIFO (11 bits: 0x22 y 0x23)
#define FIFO_BYTES_LOTE   (IMU_FRAMES_WM * 6u)        ///< Bytes de un lote completo

static uint8_t len_fifo[2];                           ///< Donde cae la lectura de FIFO_LENGTH

_Static_assert(sizeof(imu_lote_t) == IMU_FRAMES_WM * 6u, "un lote debe ser IMU_FRAMES_WM muestras de 6 bytes");
_Static_assert(((IMU_FRAMES_WM * 6u) % 4u) == 0u, "el watermark se mide en bloques de 4 bytes");

static imu_lote_t almacen_lotes[4];     ///< Lotes pendientes de procesar (4 × 160 ms de margen)
static buffer_t   cola_lotes;
static imu_lote_t lote_actual;          ///< Donde cae la lectura de la FIFO en curso
static uint8_t pmu_val;          ///< Donde cae la lectura de PMU_STATUS
static uint8_t intentos;         ///< Reenvíos de CMD hechos
static bool       leyendo;              ///< Hay una lectura de la FIFO en vuelo
static uint32_t   ult_lote_ms;          ///< Cuándo llegó el último lote (o se terminó de configurar)

static void imu_fin(void *ctx, i2c_resultado_t resultado);   // se define más abajo

/** Encola "escribir `val` en el registro `reg`". Devuelve false si la cola está llena. */
static bool escribir_reg(uint8_t reg, uint8_t val){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 2,                 // dos bytes: registro y valor
        .esc   = { reg, val },
        .n_lec = 0,                 // no se lee nada
        .lec   = NULL,
        .fin   = imu_fin,           // al terminar, vuelve a esta máquina
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

/** Callback de la alarma (corre en ISR): solo avisa al loop. */
static void alarma_cb(uint num){
    (void)num;
    eventos_publicar(EV_IMU_TIMER);
}

/** Marca el fallo y programa el reintento de la configuración. */
static void fallar(void){
    estado = IMU_FALLO;
    hardware_alarm_set_target(alarma_imu, delayed_by_ms(get_absolute_time(), FALLO_REINTENTO_MS));
}

/** Programa la próxima revisión del vigilante (cuatro por plazo del watchdog). */
static void armar_vigilancia(void){
    hardware_alarm_set_target(alarma_imu, delayed_by_ms(get_absolute_time(), IMU_WATCHDOG_MS / 4u));
}

/** ISR de INT1: reconoce el flanco y avisa. No lee nada. */
static void imu_int1_irq(void){
    uint32_t ev = gpio_get_irq_event_mask(IMU_INT_PIN);
    if(ev == 0){
        return;                         // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(IMU_INT_PIN, ev);
    eventos_publicar(EV_IMU_DATOS);
}

/** Si INT1 sigue en alto no habrá flanco nuevo: se vuelve a avisar a mano. */
static void revisar_int1(void){
    if((gpio_get_all() & IMU_INT_MASK) != 0){
        eventos_publicar(EV_IMU_DATOS);
    }
}


/** Se llama desde el loop cuando termina una transacción de este driver. */
static void imu_fin(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();  // NACK o error: no seguimos
        return;
    }

    if(estado == IMU_ARRANQUE){
        // el sensor confirmó el modo normal: toca esperar a que se estabilice
        estado = IMU_ESPERA;
        hardware_alarm_set_target(alarma_imu, delayed_by_ms(get_absolute_time(), IMU_TIEMPO_ARRANQUE_MS));
    }
    else if(estado == IMU_CONFIG){
        idx_cfg++;                          // la fila actual ya se escribió
        if(idx_cfg < N_CFG){
            if(!escribir_reg(tabla_cfg[idx_cfg].reg, tabla_cfg[idx_cfg].val)){
                fallar();
            }
        }
        else{
            estado = IMU_LISTA;             // era la última fila
            ult_lote_ms = to_ms_since_boot(get_absolute_time());
            revisar_int1();
            armar_vigilancia();
        }
    }
}

/** Termina una lectura de la FIFO (corre en el loop): guarda el lote y avisa. */
static void imu_fin_fifo(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    leyendo = false;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    if(estado != IMU_LISTA){
        return;                                     // se reconfiguró mientras tanto: el dato ya no vale
    }
    ult_lote_ms = to_ms_since_boot(get_absolute_time());
    buffer_escribir(&cola_lotes, &lote_actual);     // si está lleno, cuenta la pérdida
    eventos_publicar(EV_IMU_LOTE);
    revisar_int1();                                 // ¿quedó más en la FIFO?
}

/** Encola la lectura de un lote: escribe 0x24 (FIFO_DATA) y lee 48 bytes seguidos. */
static void leer_fifo(void){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 1,
        .esc   = { REG_FIFO_DATA },
        .n_lec = sizeof(imu_lote_t),
        .lec   = (uint8_t *)&lote_actual,
        .fin   = imu_fin_fifo,
        .ctx   = NULL
    };
    if(i2c_irq_encolar(&t)){
        leyendo = true;
    }
    else{
        fallar();  // la cola I2C estaba llena
    }
}

/** Termina la lectura de FIFO_LENGTH (corre en el loop): lee el lote solo si hay uno completo. */
static void imu_fin_longitud(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    leyendo = false;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    if(estado != IMU_LISTA){
        return;                         // se reconfiguró mientras tanto
    }
    uint16_t bytes = (uint16_t)(((len_fifo[1] & 0x07u) << 8) | len_fifo[0]);
    if(bytes >= FIFO_BYTES_LOTE){
        leer_fifo();                    // hay un lote completo: se trae
    }
    else{
        // Aviso adelantado: INT1 subió pero la longitud aún no llega a un lote.
        // Si INT1 sigue en alto no habrá otro flanco: se vuelve a mirar en 20 ms.
        if((gpio_get_all() & IMU_INT_MASK) != 0){
            hardware_alarm_set_target(alarma_imu,delayed_by_ms(get_absolute_time(), IMU_REINTENTO_MS));
        }
    }
}

/** Pregunta cuántos bytes hay en la FIFO: escribe 0x22 y lee 2 bytes. */
static void leer_longitud(void){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 1,
        .esc   = { REG_FIFO_LENGTH },
        .n_lec = 2,
        .lec   = len_fifo,
        .fin   = imu_fin_longitud,
        .ctx   = NULL
    };
    if(i2c_irq_encolar(&t)){
        leyendo = true;
    }
    else{
        fallar();  // la cola I2C estaba llena
    }
}


/** Arranca la configuración desde el principio: al inicio, tras un fallo o si el sensor dejó de entregar datos. */
static void reiniciar(void){
    leyendo  = false;
    intentos = 0;
    estado   = IMU_ARRANQUE;
    if(!escribir_reg(REG_CMD, CMD_ACC_NORMAL)){
        fallar();
    }
}

void imu_iniciar(void){
    alarma_imu = (uint)hardware_alarm_claim_unused(true);
    hardware_alarm_set_callback(alarma_imu, alarma_cb);

    buffer_init(&cola_lotes, almacen_lotes, sizeof(imu_lote_t), 4);
    leyendo = false;

    gpio_init_mask(IMU_INT_MASK);                   // INT1 como entrada
    gpio_pull_down(IMU_INT_PIN);                    // en bajo mientras el sensor no maneje el pin
    gpio_add_raw_irq_handler_masked(IMU_INT_MASK, imu_int1_irq);
    gpio_set_irq_enabled(IMU_INT_PIN, GPIO_IRQ_EDGE_RISE, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

    reiniciar();
}

/** Termina la lectura de PMU_STATUS (corre en el loop): sigue con la tabla o reintenta. */
static void imu_fin_pmu(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();
    }
    else if((pmu_val & PMU_ACC_MASK) == PMU_ACC_NORMAL){
        estado = IMU_CONFIG;                // el acelerómetro sí está activo: se configura
        idx_cfg = 0;
        if(!escribir_reg(tabla_cfg[0].reg, tabla_cfg[0].val)){
            fallar();
        }
    }
    else if(intentos < IMU_INTENTOS_MAX){
        intentos++;                         // no pasó a normal: se reenvía la orden
        estado = IMU_ARRANQUE;              // imu_fin() volverá a poner la espera
        if(!escribir_reg(REG_CMD, CMD_ACC_NORMAL)){
            fallar();
        }
    }
    else{
        fallar();  // se agotaron los intentos
    }
}

/** Encola la lectura de PMU_STATUS. */
static bool leer_pmu(void){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 1,
        .esc   = { REG_PMU_STATUS },
        .n_lec = 1,
        .lec   = &pmu_val,
        .fin   = imu_fin_pmu,
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

void imu_paso(uint32_t ev){
    if(ev & EV_IMU_TIMER){
        if(estado == IMU_ESPERA){
            estado = IMU_VERIFICA;          // venció la espera: ¿quedó en modo normal?
            if(!leer_pmu()){
                fallar();
            }
        }
        else if(estado == IMU_LISTA){
            if((to_ms_since_boot(get_absolute_time()) - ult_lote_ms) > IMU_WATCHDOG_MS){
                reiniciar();                // el sensor dejó de entregar lotes
            }
            else{
                revisar_int1();             // reintento: ¿sigue INT1 en alto?
                armar_vigilancia();
            }
        }
        else if(estado == IMU_FALLO){
            reiniciar();                    // pasó el tiempo del reintento
        }
    }

    if((ev & EV_IMU_DATOS) && (estado == IMU_LISTA) && !leyendo){
        leer_longitud();                    // primero se pregunta cuánto hay
    }
}

imu_estado_t imu_estado(void){
    return estado;
}

bool imu_lote_leer(imu_lote_t *dst){
    if(!buffer_leer(&cola_lotes, dst)){
        return false;                               // no había lotes
    }
    if(buffer_cantidad(&cola_lotes) != 0){
        eventos_publicar(EV_IMU_LOTE);              // quedan más: volver en la próxima vuelta
    }
    return true;
}

uint32_t imu_lotes_perdidos(void){
    return buffer_perdidos(&cola_lotes);
}
