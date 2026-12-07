/**
 * \file    pasos.h
 * \brief   Detector de pasos a partir de las muestras del acelerómetro.
 * \details Procesa una muestra por llamada (sin ciclos). Usa la magnitud de la
 *          aceleración, un filtro suave, la resta de la gravedad y un umbral con
 *          histéresis y tiempo mínimo entre pasos.
 */
#ifndef PASOS_H
#define PASOS_H

#include <stdint.h>
#include <stdbool.h>

/** Deja el detector en su estado inicial. Se llama antes de iniciar la sesión. */
void pasos_init(void);

/**
 * Procesa UNA muestra. Llamar cuando llegue EV_IMU_LOTE o EV_PASOS.
 * Devuelve true si en esta muestra se detectó un paso.
 */
bool pasos_procesar(void);

/** Última magnitud al cuadrado procesada: vale 8192 con 1 g (sirve para mostrar la aceleración). */
int32_t pasos_magnitud(void);

/** Pasos contados desde pasos_init(). */
uint32_t pasos_total(void);

/** Instante (ms desde el arranque) del último paso. 0 si no ha habido. */
uint32_t pasos_ultimo_ms(void);

#endif