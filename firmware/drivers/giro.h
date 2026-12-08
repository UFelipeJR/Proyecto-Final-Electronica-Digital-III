/**
 * \file    giro.h
 * \brief   Giroscopio del BMI160: una lectura por segundo con el tick del RTC, sobre i2c_irq.
 * \details No toca la FIFO ni la máquina del acelerómetro (bmi160.c). Con el acelerómetro ya configurado se enciende
 *          el giroscopio en modo normal, se espera un tick, se configura (25 Hz, ±2000 °/s) y se verifica que el sensor
 *          quedó en modo normal. Después, cada tick lee los 6 bytes del giro y guarda la magnitud de la velocidad
 *          angular. Todo avanza por eventos: las transacciones I2C terminan en sus funciones de fin y no se espera nada.
 */
#ifndef GIRO_H
#define GIRO_H

#include <stdint.h>
#include <stdbool.h>

/** Se llama con EV_TICK_1S: avanza el arranque o pide la lectura de la velocidad angular. */
void giro_paso(uint32_t ev);

bool     giro_valido(void);     ///< Hay una lectura reciente del giroscopio
float    giro_dps(void);        ///< Magnitud de la velocidad angular, en grados por segundo
uint32_t giro_errores(void);

/** Bajo consumo: suspende el giroscopio y deja de leerlo (solo se reanuda reiniciando el equipo). */
void giro_detener(void);    ///< Transacciones que fallaron

#endif
