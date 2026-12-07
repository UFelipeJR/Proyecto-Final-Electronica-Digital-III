/**
 * \file    marcha.h
 * \brief   Reconocimiento de la marcha a partir de los pasos del detector.
 * \details Un paso suelto no es caminar. La marcha empieza cuando llegan MARCHA_PASOS_CONFIRMA
 *          pasos seguidos, sin pausas mayores a MARCHA_INTERVALO_MAX_MS; en ese momento se
 *          cuentan también los pasos que estaban en espera. La marcha termina cuando pasa
 *          MARCHA_INTERVALO_MAX_MS sin pasos, y su fin es el instante del último paso.
 */
#ifndef MARCHA_H
#define MARCHA_H

#include <stdint.h>
#include <stdbool.h>

/** Estado inicial: sin marcha. `ahora_ms` es la referencia de inactividad hasta la primera caminata. */
void marcha_init(uint32_t ahora_ms);

/** El detector encontró un paso en el instante `t_ms`. */
void marcha_paso(uint32_t t_ms);

/** Revisa si la marcha terminó por falta de pasos. Se llama en cada vuelta del loop. */
void marcha_actualizar(uint32_t ahora_ms);

/** true mientras hay una caminata en curso. */
bool marcha_caminando(void);

/** Pasos que pertenecen a caminatas reconocidas (los pasos sueltos no cuentan). */
uint32_t marcha_total(void);

/** Instante del último paso de la última caminata (referencia de inactividad). */
uint32_t marcha_fin_ms(void);

#endif
