/**
 * \file    apagado.h
 * \brief   Apagado por batería agotada, para no descargar de más las pilas NiMH.
 * \details Cuando bateria_critica() se cumple: se muestra "BATERIA BAJA" durante
 *          APAGADO_AVISO_MS, la pantalla y su luz se apagan (reposo definitivo, con el reloj
 *          bajo si es posible) y, con el bus I2C en calma, se enmascaran todas las
 *          interrupciones y el procesador queda en WFI hasta que se reinicie.
 *          La IMU y el INA226 siguen alimentados: el consumo restante es de pocos mA.
 */
#ifndef APAGADO_H
#define APAGADO_H

#include <stdint.h>
#include <stdbool.h>

/** Deja el apagado en estado normal. Se llama antes de la sesión. */
void apagado_init(void);

/** Avanza el apagado. Se llama en cada vuelta del loop, antes de energia_paso(). */
void apagado_paso(uint32_t ahora_ms);

/** true desde que se detecta la batería agotada: el botón ya no debe cambiar de pantalla. */
bool apagado_activo(void);

#endif
