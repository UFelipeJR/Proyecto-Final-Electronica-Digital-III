/**
 * \file    bateria.c
 * \brief   Implementación de la estimación del porcentaje de batería.
 */
#include "bateria.h"
#include <stdbool.h>
#include "config.h"
#include "drivers/ina226.h"

/** Una fila de la tabla de carga. */
typedef struct {
    uint16_t mv;     ///< Tensión por celda, en mV
    uint8_t  pct;    ///< Porcentaje de carga que le corresponde (0 a 100)
} fila_bat_t;

/**
 * Tensión de una celda NiMH frente al estado de carga (valores típicos, de mayor a menor).
 * Fuente: tabla "NiMH Battery Voltage Chart", batteryskills.com. Son aproximados: varían con la
 * temperatura, la edad de la celda y la corriente, y la curva es plana entre 1.2 y 1.3 V.
 */
static const fila_bat_t tabla[] = {
    {1400, 100}, {1350, 90}, {1320, 80}, {1290, 70}, {1250, 60}, {1220, 50},
    {1190,  40}, {1160, 30}, {1120, 20}, {1080, 10}, {1000,  0},
};
#define N_TABLA   (sizeof(tabla) / sizeof(tabla[0]))

static uint32_t ult_lectura;     ///< Última lectura del INA226 ya usada
static uint32_t acum;            ///< Tensión del paquete filtrada, multiplicada por 2^BAT_FILTRO_SHIFT
static uint32_t mv_celda;
static uint8_t  pct = BATERIA_DESCONOCIDA;
static uint8_t  bajas;           ///< Lecturas seguidas por debajo del corte

/** Interpola el % en la tabla. Son 11 filas: el recorrido está acotado. */
static uint8_t pct_de(uint32_t mv){
    if(mv >= tabla[0].mv){
        return 100u;
    }
    for(uint32_t i = 1; i < N_TABLA; i++){
        if(mv >= tabla[i].mv){
            uint32_t dv = tabla[i - 1].mv - tabla[i].mv;
            uint32_t dp = tabla[i - 1].pct - tabla[i].pct;
            return (uint8_t)(tabla[i].pct + ((mv - tabla[i].mv) * dp + dv / 2u) / dv);
        }
    }
    return 0u;
}

void bateria_init(void){
    ult_lectura = 0;
    acum        = 0;
    mv_celda    = 0;
    pct         = BATERIA_DESCONOCIDA;
    bajas       = 0;
}

void bateria_paso(void){
    uint32_t n = ina_lecturas();
    if(n == ult_lectura){
        return;                                  // no hay lectura nueva
    }
    ult_lectura = n;

    int32_t ma = ina_ma();
    if(ma < 0){
        ma = 0;                                  // cargando o ruido: no se compensa
    }
    uint32_t vacio = ina_mv() + ((uint32_t)ma * BAT_RINT_MOHM) / 1000u;   // mA * mOhm / 1000 = mV

    if(pct == BATERIA_DESCONOCIDA){
        acum = vacio << BAT_FILTRO_SHIFT;        // primera lectura: el filtro arranca en ella
    }
    else{
        acum = acum - (acum >> BAT_FILTRO_SHIFT) + vacio;
    }
    mv_celda = (acum >> BAT_FILTRO_SHIFT) / BAT_CELDAS;

    uint8_t p = pct_de(mv_celda);
    if(pct == BATERIA_DESCONOCIDA || p < pct || p >= pct + BAT_SUBIDA_PCT){
        pct = p;
    }

    if(ina_mv() < BAT_AUSENTE_MV || mv_celda > BAT_CORTE_MV_CELDA){
        bajas = 0;                               // sin batería conectada, o carga suficiente
    }
    else if(bajas < BAT_CORTE_LECTURAS){
        bajas++;
    }
}

uint8_t bateria_pct(void){
    return pct;
}

bool bateria_critica(void){
    return bajas >= BAT_CORTE_LECTURAS;
}

uint32_t bateria_mv_celda(void){
    return mv_celda;
}
