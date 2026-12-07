/**
 * \file    ds3231.h
 * \brief   DS3231 en I2C1: lee hora y fecha una vez por EV_TICK_1S.
 */
#ifndef DS3231_H
#define DS3231_H

#include <stdint.h>
#include <stdbool.h>

#define RTC_ADDR   0x68u

typedef struct {
    uint8_t hora, minuto, segundo;
    uint8_t dia, mes;               ///< dia del mes y mes
    uint16_t anio;
} rtc_hora_t;

void ds3231_paso(uint32_t ev);
bool ds3231_conectado(void);
rtc_hora_t ds3231_hora(void);
uint32_t ds3231_errores(void);

#endif
