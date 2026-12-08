/**
 * \file    trama.h
 * \brief   Trama de telemetría para el PC (Bluetooth): una línea de texto con campos fijos y suma de verificación.
 * \details Formato (siempre los mismos campos y en el mismo orden; un dato sin lectura va como "-"):
 *            $PB,BPM=72,SPO2=98,TEMP=36.5,AMB=24.1,GSR=4.2,EST=0,ACE=1.0,GIR=-,PAS=1234,BAT=84,V=4.05,I=120,POT=486,
 *            YMD=261207,HMS=131507,SEN=3F*5A\n
 *          La suma de verificación son dos dígitos hexadecimales: el XOR de todos los caracteres entre '$' y '*'
 *          (sin incluirlos). La línea termina en '\n'. Esta función no usa el SDK: solo da formato al texto.
 */
#ifndef TRAMA_H
#define TRAMA_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "datos.h"

/** Lo que la trama necesita y no está en datos_t. */
typedef struct {
    bool     amb_ok;       ///< Hay temperatura ambiente
    int32_t  amb_cc;       ///< Temperatura ambiente, en centésimas de grado
    uint8_t  segundo;      ///< Segundos del reloj (0..59)
    uint8_t  sensores;     ///< Sensores que responden: bit0 INA226, 1 IMU, 2 MAX30102, 3 MLX90614, 4 DS3231, 5 GSR
} trama_extra_t;

/** Tamaño recomendado del buffer. */
#define TRAMA_MAX  192u

/** Escribe la trama completa (con '\n' y '\0'). Devuelve su largo sin contar el '\0', o 0 si no cupo. */
size_t trama_armar(const datos_t *d, const trama_extra_t *x, char *dst, size_t n);

#endif
