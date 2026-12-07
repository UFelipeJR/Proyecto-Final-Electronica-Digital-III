/**
 * \file    bateria.h
 * \brief   Porcentaje restante de la batería (3 celdas NiMH) a partir de su tensión.
 * \details Con cada lectura nueva del INA226:
 *          1. Tensión en vacío estimada: V + I * Rint (la carga hace caer la tensión).
 *          2. Promedio móvil exponencial para quitar el ruido y los picos de consumo.
 *          3. Tensión por celda y tabla tensión -> % con interpolación lineal.
 *          4. El % mostrado solo baja; sube únicamente si la estimación lo supera en
 *             BAT_SUBIDA_PCT (se cambiaron o cargaron las pilas).
 */
#ifndef BATERIA_H
#define BATERIA_H

#include <stdint.h>
#include <stdbool.h>

/** Valor de bateria_pct() mientras no hay ninguna lectura. */
#define BATERIA_DESCONOCIDA   255u

/** Borra la estimación: el primer resultado del INA226 arranca el filtro. */
void bateria_init(void);

/** Si el INA226 tiene una lectura nueva, actualiza la estimación. Se llama en cada vuelta del loop. */
void bateria_paso(void);

/** Porcentaje restante, 0 a 100, o BATERIA_DESCONOCIDA. */
uint8_t bateria_pct(void);

/** true cuando la tensión por celda lleva BAT_CORTE_LECTURAS lecturas seguidas bajo BAT_CORTE_MV_CELDA. */
bool bateria_critica(void);

/** Tensión por celda ya compensada y filtrada, en mV (para depurar y para el informe). */
uint32_t bateria_mv_celda(void);

#endif
