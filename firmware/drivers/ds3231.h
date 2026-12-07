/**
 * \file    ds3231.h
 * \brief   DS3231 en I2C1: su salida SQW a 1 Hz marca cada segundo (EV_TICK_1S) y en cada marca se lee la hora.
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

/** Configura SQW a 1 Hz y su interrupción por flanco de bajada. Llamar después de i2c_irq_init(). */
void ds3231_iniciar(void);

/** Se llama con EV_TICK_1S: pide la lectura de la hora si no hay otra en curso. */
void ds3231_paso(uint32_t ev);

/** Escribe fecha y hora en el reloj (segundos en 0 si h.segundo = 0). Devuelve false si no se pudo encolar. */
bool ds3231_ajustar(const rtc_hora_t *h);

/** Días del mes (considera bisiestos). */
uint8_t ds3231_dias_del_mes(uint16_t anio, uint8_t mes);

bool       ds3231_conectado(void);
rtc_hora_t ds3231_hora(void);
uint32_t   ds3231_errores(void);

#endif
