/**
 * \file    ina226.c
 * \brief   Implementación del driver del INA226.
 */
#include "ina226.h"
#include "config.h"
#include "eventos.h"
#include "i2c_irq.h"
#include "pico/time.h"
#include "hardware/timer.h"

#define REG_CONFIG     0x00u
#define REG_SHUNT      0x01u
#define REG_BUS        0x02u
#define REG_MASK       0x06u     ///< Mask/Enable: su bit 3 (CVRF) indica resultado nuevo; leerlo lo borra
#define CVRF_BIT       0x0008u
/** Promedio de 512, conversión de 1.1 ms (bus y shunt), continuo: un resultado cada 512 x 2.2 ms = 1.126 s. */
#define CONFIG_VALOR   0x4927u

static ina_estado_t estado = INA_APAGADO;
static uint         alarma_ina;
static uint8_t      lec_v[2];            ///< Aquí cae la lectura del bus (big-endian)
static uint8_t      lec_i[2];            ///< Aquí cae la lectura del shunt (big-endian)
static uint8_t      lec_f[2];            ///< Aquí cae el registro Mask/Enable (big-endian)
static uint32_t     mv;
static int32_t      ma;
static int32_t      ua;
static bool         valida;
static uint32_t     lecturas;            ///< Mediciones completas desde el arranque

static void fin_config(void *ctx, i2c_resultado_t resultado);
static void fin_flag(void *ctx, i2c_resultado_t resultado);
static void fin_v(void *ctx, i2c_resultado_t resultado);
static void fin_i(void *ctx, i2c_resultado_t resultado);

/** Callback de la alarma (corre en ISR): solo avisa al loop. */
static void alarma_cb(uint num){
    (void)num;
    eventos_publicar(EV_BATERIA);
}

/** Programa la próxima medición. */
static void programar(void){
    hardware_alarm_set_target(alarma_ina, delayed_by_ms(get_absolute_time(), INA_PERIODO_MS));
}

/** Marca el fallo y programa el reintento de la configuración. */
static void fallar(void){
    estado = INA_FALLO;
    hardware_alarm_set_target(alarma_ina, delayed_by_ms(get_absolute_time(), FALLO_REINTENTO_MS));
}

/** Encola "escribir el registro de 16 bits". */
static bool escribir16(uint8_t reg, uint16_t val, i2c_fin_t fin){
    i2c_trans_t t = {
        .dir   = INA_ADDR,
        .n_esc = 3,
        .esc   = { reg, (uint8_t)(val >> 8), (uint8_t)(val & 0xFFu) },
        .n_lec = 0,
        .lec   = NULL,
        .fin   = fin,
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

/** Encola "leer un registro de 16 bits en `dst`". */
static bool leer16(uint8_t reg, uint8_t *dst, i2c_fin_t fin){
    i2c_trans_t t = {
        .dir   = INA_ADDR,
        .n_esc = 1,
        .esc   = { reg },
        .n_lec = 2,
        .lec   = dst,
        .fin   = fin,
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

/** Termina la escritura de la configuración: pasa a esperar y programa la primera consulta. */
static void fin_config(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();  // el módulo no contestó
        return;
    }
    estado = INA_REPOSO;
    programar();
}

/** Termina la lectura del registro Mask/Enable: si hay un resultado nuevo lo lee; si no, vuelve a esperar. */
static void fin_flag(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    uint16_t mask = (uint16_t)(((uint16_t)lec_f[0] << 8) | lec_f[1]);
    if((mask & CVRF_BIT) != 0){
        estado = INA_LEE_V;                 // hay un resultado nuevo: se lee tensión y luego corriente
        if(!leer16(REG_BUS, lec_v, fin_v)){
            fallar();
        }
    }
    else{
        estado = INA_REPOSO;                // todavía no: se vuelve a preguntar más tarde
        programar();
    }
}

/** Termina la lectura de la tensión del bus (1 LSB = 1.25 mV) y pide la del shunt. */
static void fin_v(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    uint32_t raw = ((uint32_t)lec_v[0] << 8) | lec_v[1];
    mv = (raw * 5u) / 4u;                   // 1 LSB = 1.25 mV
    estado = INA_LEE_I;
    if(!leer16(REG_SHUNT, lec_i, fin_i)){
        fallar();
    }
}

/** Termina la lectura del shunt: calcula la corriente, da por completa la medición y programa la siguiente consulta. */
static void fin_i(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    int16_t raw = (int16_t)(((uint16_t)lec_i[0] << 8) | lec_i[1]);
    ua = ((int32_t)raw * 2500) / (int32_t)INA_SHUNT_MOHM;       // 1 LSB = 2.5 uV; uV / mOhm = mA
    ma = (ua >= 0) ? (ua + 500) / 1000 : (ua - 500) / 1000;     // mA redondeados
    valida = true;
    lecturas++;
    estado = INA_REPOSO;
    programar();
}

void ina_iniciar(void){
    alarma_ina = (uint)hardware_alarm_claim_unused(true);
    hardware_alarm_set_callback(alarma_ina, alarma_cb);

    estado = INA_CONFIG;
    if(!escribir16(REG_CONFIG, CONFIG_VALOR, fin_config)){
        fallar();
    }
}

void ina_paso(uint32_t ev){
    if(!(ev & EV_BATERIA)){
        return;
    }
    if(estado == INA_REPOSO){
        estado = INA_LEE_FLAG;
        if(!leer16(REG_MASK, lec_f, fin_flag)){
            fallar();
        }
    }
    else if(estado == INA_FALLO){
        estado = INA_CONFIG;                // pasó el tiempo del reintento: se vuelve a configurar
        if(!escribir16(REG_CONFIG, CONFIG_VALOR, fin_config)){
            fallar();
        }
    }
}

ina_estado_t ina_estado(void) { return estado; }
bool         ina_valida(void) { return valida; }
uint32_t     ina_mv(void)     { return mv; }
int32_t      ina_ma(void)     { return ma; }
int32_t      ina_ua(void)     { return ua; }
uint32_t     ina_lecturas(void) { return lecturas; }
