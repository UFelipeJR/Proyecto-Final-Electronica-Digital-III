/**
 * \file    panel.h
 * \brief   Panel de prueba: una fila por dispositivo (estado + valor) y el encoder, dibujado en la TFT.
 */
#ifndef PANEL_H
#define PANEL_H

#include <stdint.h>
#include "drivers/bmi160.h"

/** Arma las alarmas de 1 s (EV_TICK_1S) y de refresco (EV_PANEL). Se llama antes del ciclo principal. */
void panel_iniciar(void);

/** Entrega los datos mas recientes (los llama main al procesar cada evento). */
void panel_max(uint32_t rojo, uint32_t ir);
void panel_imu(const imu_muestra_t *m);
void panel_encoder_paso(int8_t paso);
void panel_encoder_pulso(void);

/** Dibuja como mucho un texto por llamada, solo si el display esta libre. */
void panel_paso(void);

#endif
