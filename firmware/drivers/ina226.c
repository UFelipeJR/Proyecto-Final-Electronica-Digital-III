/**
 * \file    ina226.c
 * \brief   Implementación del driver del INA226.
 */
#include "ina226.h"
#include "config.h"
#include "eventos.h"
#include "i2c_irq.h"
#include "pico/time.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"

#define REG_CONFIG     0x00u
#define REG_SHUNT      0x01u
#define REG_BUS        0x02u
#define REG_MASK       0x06u     ///< Mask/Enable: su bit 3 (CVRF) indica resultado nuevo; leerlo lo borra
#define CVRF_BIT       0x0008u
#define CNVR_BIT       0x0400u   ///< En Mask/Enable: el pin ALERT se activa cuando hay un resultado nuevo (CVRF)
/** Promedio de 512, conversión de 1.1 ms (bus y shunt), continuo: un resultado cada 512 x 2.2 ms = 1.126 s. */
#define CONFIG_VALOR   0x4927u

static ina_estado_t estado = INA_APAGADO;
static uint8_t      lec_v[2];            ///< Aquí cae la lectura del bus (big-endian)
static uint8_t      lec_i[2];            ///< Aquí cae la lectura del shunt (big-endian)
static uint8_t      lec_f[2];            ///< Aquí cae el registro Mask/Enable (big-endian)
static uint32_t     mv;
static int32_t      ma;
static int32_t      ua;
static bool         valida;
static uint32_t     lecturas;            ///< Mediciones completas desde el arranque

static void fin_config(void *ctx, i2c_resultado_t resultado);
static void fin_mascara(void *ctx, i2c_resultado_t resultado);
static void fin_flag(void *ctx, i2c_resultado_t resultado);
static void fin_v(void *ctx, i2c_resultado_t resultado);
static void fin_i(void *ctx, i2c_resultado_t resultado);

/** Se agotó la espera del reintento (corre en la IRQ del pool de alarmas): solo avisa al loop. */
static int64_t reintento_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    eventos_publicar(EV_BATERIA);
    return 0;
}

/** ISR del pin ALERT: reconoce el flanco de bajada y avisa. No lee nada. */
static void alert_irq(void){
    uint32_t ev = gpio_get_irq_event_mask(INA_ALERT_PIN);
    if(ev == 0){
        return;                         // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(INA_ALERT_PIN, ev);
    eventos_publicar(EV_BATERIA);
}

/** Si ALERT sigue en bajo no habrá flanco nuevo: se vuelve a avisar a mano. */
static void revisar_alert(void){
    if((gpio_get_all() & INA_ALERT_MASK) == 0){
        eventos_publicar(EV_BATERIA);
    }
}

/** Marca el fallo y programa el reintento de la configuración. */
static void fallar(void){
    estado = INA_FALLO;
    add_alarm_in_ms(FALLO_REINTENTO_MS, reintento_cb, NULL, true);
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

/** Termina la escritura de la configuración: sigue con la máscara que activa el pin ALERT. */
static void fin_config(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();  // el módulo no contestó
        return;
    }
    if(!escribir16(REG_MASK, CNVR_BIT, fin_mascara)){
        fallar();
    }
}

/** Termina la escritura de Mask/Enable: queda esperando que ALERT avise el primer resultado. */
static void fin_mascara(void *ctx, i2c_resultado_t resultado){
    (void)ctx;
    if(resultado != I2C_OK){
        fallar();
        return;
    }
    estado = INA_REPOSO;
    revisar_alert();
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
        estado = INA_REPOSO;                // todavía no: espera el próximo aviso de ALERT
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

/** Termina la lectura del shunt: calcula la corriente, da por completa la medición y avisa que hay datos. */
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
    eventos_publicar(EV_BAT_LISTA);
    revisar_alert();
}

void ina_iniciar(void){
    gpio_init(INA_ALERT_PIN);
    gpio_set_dir(INA_ALERT_PIN, GPIO_IN);
    gpio_pull_up(INA_ALERT_PIN);                    // ALERT es de colector abierto
    gpio_add_raw_irq_handler_masked(INA_ALERT_MASK, alert_irq);
    gpio_set_irq_enabled(INA_ALERT_PIN, GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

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
        estado = INA_LEE_FLAG;             // leer Mask/Enable borra el flag y suelta ALERT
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
