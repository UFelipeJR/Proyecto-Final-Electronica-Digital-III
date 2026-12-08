/**
 * \file    mlx90614.c
 * \brief   MLX90614: dos lecturas encadenadas (objeto y ambiente), cada una escribe el comando
 *          y lee 3 bytes con inicio repetido (el sensor solo contesta bien a ese formato).
 */
#include "mlx90614.h"
#include "i2c_irq.h"
#include "eventos.h"

#define REG_TAMB   0x06u
#define REG_TOBJ1  0x07u

static uint8_t  lec[3];                 ///< LSB, MSB, PEC
static bool     ocupado;
static bool     detenido;      ///< Bajo consumo: ya no se consulta
static bool     conectado;
static int32_t  obj_cc, amb_cc;
static uint32_t errores;

static void fin_amb(void *ctx, i2c_resultado_t r);

static bool pedir(uint8_t reg, i2c_fin_t fin){
    i2c_trans_t t = { .bus = 1, .dir = MLX_ADDR, .n_esc = 1, .esc = { reg },
                      .n_lec = 3, .lec = lec, .fin = fin, .ctx = 0 };
    return i2c_irq_encolar(&t);
}

/** Convierte el valor crudo (0.02 K por LSB) a centesimas de grado C. Devuelve false si el sensor marco error. */
static bool convertir(int32_t *cc){
    uint16_t raw = (uint16_t)(((uint16_t)lec[1] << 8) | lec[0]);
    if(raw & 0x8000u){
        return false;
    }
    *cc = (int32_t)raw * 2 - 27315;
    return true;
}

static void fallar(void){
    ocupado = false;
    conectado = false;
    errores++;
}

static void fin_obj(void *ctx, i2c_resultado_t r){
    (void)ctx;
    if((r != I2C_OK) || !convertir(&obj_cc)){
        fallar();
        return;
    }
    if(!pedir(REG_TAMB, fin_amb)){
        fallar();
    }
}

static void fin_amb(void *ctx, i2c_resultado_t r){
    (void)ctx;
    if((r != I2C_OK) || !convertir(&amb_cc)){
        fallar();
        return;
    }
    conectado = true;
    ocupado = false;
}

void mlx_paso(uint32_t ev){
    if((ev & EV_TICK_1S) && !ocupado && !detenido){
        ocupado = true;
        if(!pedir(REG_TOBJ1, fin_obj)){
            fallar();
        }
    }
}

void mlx_detener(void){
    detenido = true;
}

bool     mlx_conectado(void)  { return conectado; }
int32_t  mlx_objeto_cc(void)  { return obj_cc; }
int32_t  mlx_ambiente_cc(void){ return amb_cc; }
uint32_t mlx_errores(void)    { return errores; }
