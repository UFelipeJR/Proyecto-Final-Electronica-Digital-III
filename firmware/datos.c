/**
 * \file    datos.c
 * \brief   Valores iniciales de los datos: sin lectura todavía (DATO_ND) hasta que cada sensor entregue la suya.
 */
#include "datos.h"

datos_t datos = {
    .pasos   = 0,
    .hora    = 0,
    .minuto  = 0,
    .dia     = 1,
    .mes     = 1,
    .anio    = 26,
    .dia_sem = 0,
    .bateria = 0,
    .pulso   = DATO_ND,
    .spo2    = DATO_ND,
    .temp    = DATO_ND,
    .gsr     = DATO_ND,
    .acel    = DATO_ND,
    .giro    = DATO_ND,
    .volt    = DATO_ND,
    .corr    = DATO_ND,
    .pot     = DATO_ND,
    .imu_ok  = 0,
    .rtc_ok  = 0,
    .estres  = 0
};
