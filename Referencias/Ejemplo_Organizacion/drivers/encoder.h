/**
 * \file    encoder.h
 * \brief   Driver de rotación del encoder KY-040 (polling + IRQs).
 * \details La ISR solo captura el estado de los pines CLK y DT. La decodificación
 *          del giro se hace en el ciclo principal, un estado por vuelta.
 */
#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include <stdbool.h>

/** Configura pines e interrupciones. Se llama antes de iniciar la sesión. */
void encoder_init(void);

/**
 * Procesa una muestra pendiente. Se llama cuando llega EV_ENCODER_GIRO.
 * \param paso  Recibe +1 o -1 cuando se completa un clic.
 * \return true si se completó un clic (y `paso` es válido).
 */
bool encoder_procesar(int8_t *paso);

/** Muestras perdidas porque el buffer se llenó. */
uint32_t encoder_perdidos(void);

/**
 * Avanza la máquina de estados del pulsador. Se llama cuando llega
 * EV_BOTON_BORDE o EV_BOTON_TIMER, pasándole los eventos recibidos.
 * \param ev  Máscara de eventos de la vuelta actual.
 * \return true una sola vez por cada pulsación confirmada.
 */
bool encoder_boton_procesar(uint32_t ev);

#endif