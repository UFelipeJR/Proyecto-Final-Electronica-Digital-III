/**
 * \file    datos.h
 * \brief   Datos que muestra la interfaz. Los sensores los escriben y avisan con EV_DATOS.
 */
#ifndef DATOS_H
#define DATOS_H

#include <stdint.h>

#define DATO_ND  0xFFFFu   ///< Valor de un dato que no está disponible

typedef struct {
    uint16_t pasos;      ///< Pasos del día
    uint8_t  hora;       ///< 0..23
    uint8_t  minuto;     ///< 0..59
    uint8_t  dia;        ///< 1..31
    uint8_t  mes;        ///< 1..12
    uint8_t  anio;       ///< Últimos dos dígitos
    uint8_t  dia_sem;    ///< 0 = lunes ... 6 = domingo
    uint8_t  bateria;    ///< 0..100 %
    uint16_t pulso;      ///< BPM (DATO_ND si no hay)
    uint16_t spo2;       ///< %
    uint16_t temp;       ///< Décimas de grado C (365 = 36.5)
    uint16_t gsr;        ///< Décimas de microsiemens (35 = 3.5 uS)
    uint16_t acel;       ///< Aceleración en décimas de g
    uint16_t giro;       ///< Velocidad angular en grados por segundo
    uint16_t volt;       ///< Voltaje de la batería en mV
    uint16_t corr;       ///< Corriente en mA
    uint16_t pot;        ///< Potencia en mW
    uint8_t  imu_ok;     ///< 1 si la IMU responde
    uint8_t  rtc_ok;     ///< 1 si el reloj responde
    int8_t   estres;     ///< -1 no estrés, 0 sin datos suficientes, +1 estrés
    uint8_t  actividad;  ///< 0 quieto, 1 caminando, 2 moviendo el brazo (mov_estado_t)
    uint8_t  aviso;      ///< Lo que muestra la pantalla de inicio: 0 nada, 1 movimiento, 2 sensor caído, 3 batería baja
} datos_t;

extern datos_t datos;

#endif
