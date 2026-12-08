/**
 * \file    sensores.h
 * \brief   Une los drivers de sensores con lo que muestra la interfaz (datos_t) y con el modelo de estrés.
 * \details Cada función se llama desde un solo `if` del ciclo principal, con el evento que la dispara.
 */
#ifndef SENSORES_H
#define SENSORES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/** Procesa una muestra del acelerómetro: detector de pasos y reconocimiento de la marcha (EV_IMU_LOTE y EV_PASOS). */
void sensores_pasos(void);

/** Procesa una muestra del MAX30102 hacia el detector de pulsos (EV_MAX_MUESTRA). */
void sensores_max(void);

/** Procesa una trama del GSR; a 4 Hz entrega una muestra de conductancia al modelo (EV_GSR). */
void sensores_gsr(void);

/** Una vez por segundo (EV_TICK_1S): cierra segmentos del modelo, copia las lecturas a `datos` y avisa a la interfaz. */
void sensores_segundo(void);

/** El INA226 entregó una lectura nueva (EV_BAT_LISTA): recalcula el porcentaje de batería. */
void sensores_bateria(void);

/** Cuenta un clic del encoder y una pulsación (para la fila ENCODER del panel de validación). */
void sensores_giro(void);
void sensores_pulso(void);

/**
 * Texto de la fila `fila` (0 = INA226, 1 = BMI160, 2 = MAX30102, 3 = MLX90614, 4 = DS3231, 5 = GSR, 6 = ENCODER,
 * 7 = ACTUADORES). Devuelve true si el dispositivo responde; en ese caso `dst` lleva su valor.
 */
bool sensores_fila(uint8_t fila, char *dst, size_t n);

/** Resumen del modelo de estrés: clase, pulsos en 30 s, rango y media de EDA y puntaje z. */
void sensores_estres_texto(char *dst, size_t n);

/** Arma la trama de telemetría con los datos de este momento. Devuelve su largo (0 si no cupo). */
size_t sensores_trama(char *dst, size_t n);

#endif
