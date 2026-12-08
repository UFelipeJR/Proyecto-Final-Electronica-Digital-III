/**
 * \file    giro.c
 * \brief   Giroscopio del BMI160: arranque por pasos y una lectura por tick de 1 s.
 */
#include "giro.h"
#include <math.h>
#include <stddef.h>
#include "config.h"
#include "eventos.h"
#include "i2c_irq.h"
#include "bmi160.h"

#define REG_PMU_STATUS   0x03u
#define PMU_GYR_MASK     0x0Cu    ///< Bits del estado del giroscopio
#define PMU_GYR_NORMAL   0x04u    ///< 01 = modo normal
#define REG_GYR_DATA     0x0Cu    ///< GYR_X LSB; después siguen X MSB, Y y Z (6 bytes)
#define REG_CMD          0x7Eu
#define CMD_GYR_NORMAL   0x15u
#define CMD_GYR_SUSPEND  0x14u
#define DPS_POR_LSB      (1.0f / 16.4f)    ///< ±2000 °/s: 16.4 LSB por °/s

typedef struct { uint8_t reg; uint8_t val; } giro_cfg_t;

static const giro_cfg_t tabla_cfg[] = {
    {0x42, 0x26},   // GYR_CONF: 25 Hz, filtro normal
    {0x43, 0x00},   // GYR_RANGE: ±2000 °/s
};
#define N_CFG   (sizeof(tabla_cfg) / sizeof(tabla_cfg[0]))

typedef enum {
    G_APAGADO,      ///< Sin arrancar: el próximo tick envía el comando de modo normal
    G_ARRANCANDO,   ///< Comando de modo normal en vuelo
    G_ESPERA,       ///< Comando enviado: el próximo tick (>= 1 s) empieza la configuración
    G_CONFIG,       ///< Escribiendo la tabla de configuración
    G_VERIFICA,     ///< Configurado: el próximo tick lee el estado del sensor
    G_PMU,          ///< Lectura de PMU_STATUS en vuelo
    G_LISTO         ///< Midiendo: una lectura por tick
} giro_estado_t;

static giro_estado_t estado = G_APAGADO;
static uint8_t       idx_cfg;
static uint8_t       pmu_val;
static uint8_t       dato[6];
static bool          leyendo;
static bool          valido;
static bool          detenido;            ///< Bajo consumo: ya no se lee ni se reinicia
static float         dps;
static uint32_t      errores;

static void fallar(void){
    errores++;
    estado = G_APAGADO;                  // se vuelve a intentar desde el principio en el próximo tick
    valido = false;
    leyendo = false;
}

static void fin_cfg(void *ctx, i2c_resultado_t r);

/** Encola "escribir `val` en el registro `reg`" con la función de fin dada. */
static bool escribir_reg(uint8_t reg, uint8_t val, i2c_fin_t fin){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 2,
        .esc   = { reg, val },
        .n_lec = 0,
        .lec   = NULL,
        .fin   = fin,
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

static void fin_nada(void *ctx, i2c_resultado_t r){
    (void)ctx;
    (void)r;
}

static void fin_cmd(void *ctx, i2c_resultado_t r){
    (void)ctx;
    if(r != I2C_OK){
        fallar();
        return;
    }
    estado = G_ESPERA;
}

static void fin_cfg(void *ctx, i2c_resultado_t r){
    (void)ctx;
    if(r != I2C_OK){
        fallar();
        return;
    }
    idx_cfg++;
    if(idx_cfg < N_CFG){
        if(!escribir_reg(tabla_cfg[idx_cfg].reg, tabla_cfg[idx_cfg].val, fin_cfg)){
            fallar();
        }
    }
    else{
        estado = G_VERIFICA;
    }
}

static void fin_pmu(void *ctx, i2c_resultado_t r){
    (void)ctx;
    if((r == I2C_OK) && ((pmu_val & PMU_GYR_MASK) == PMU_GYR_NORMAL)){
        estado = G_LISTO;
    }
    else{
        fallar();                        // no quedó en modo normal: se reintenta
    }
}

static void fin_dato(void *ctx, i2c_resultado_t r){
    (void)ctx;
    leyendo = false;
    if(r != I2C_OK){
        errores++;
        valido = false;
        return;
    }
    float x = (float)(int16_t)(((uint16_t)dato[1] << 8) | dato[0]);
    float y = (float)(int16_t)(((uint16_t)dato[3] << 8) | dato[2]);
    float z = (float)(int16_t)(((uint16_t)dato[5] << 8) | dato[4]);
    dps = sqrtf(x * x + y * y + z * z) * DPS_POR_LSB;
    valido = true;
}

static bool leer(uint8_t reg, uint8_t *dst, uint8_t n, i2c_fin_t fin){
    i2c_trans_t t = {
        .dir   = IMU_ADDR,
        .n_esc = 1,
        .esc   = { reg },
        .n_lec = n,
        .lec   = dst,
        .fin   = fin,
        .ctx   = NULL
    };
    return i2c_irq_encolar(&t);
}

void giro_paso(uint32_t ev){
    if(!(ev & EV_TICK_1S) || detenido){
        return;
    }
    if(imu_estado() != IMU_LISTA){
        estado = G_APAGADO;              // el acelerómetro se está reconfigurando: se espera
        valido = false;
        return;
    }
    if(estado == G_APAGADO){
        estado = G_ARRANCANDO;
        if(!escribir_reg(REG_CMD, CMD_GYR_NORMAL, fin_cmd)){
            fallar();
        }
    }
    else if(estado == G_ESPERA){
        estado = G_CONFIG;
        idx_cfg = 0;
        if(!escribir_reg(tabla_cfg[0].reg, tabla_cfg[0].val, fin_cfg)){
            fallar();
        }
    }
    else if(estado == G_VERIFICA){
        estado = G_PMU;
        if(!leer(REG_PMU_STATUS, &pmu_val, 1, fin_pmu)){
            fallar();
        }
    }
    else if((estado == G_LISTO) && !leyendo){
        leyendo = true;
        if(!leer(REG_GYR_DATA, dato, sizeof dato, fin_dato)){
            leyendo = false;
            errores++;
        }
    }
}

void giro_detener(void){
    detenido = true;
    valido = false;
    escribir_reg(REG_CMD, CMD_GYR_SUSPEND, fin_nada);       // el giroscopio pasa a suspensión
}

bool     giro_valido(void){ return valido; }
float    giro_dps(void)   { return dps; }
uint32_t giro_errores(void){ return errores; }
