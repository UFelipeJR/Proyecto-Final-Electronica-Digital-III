/**
 * \file    mlx90614.h
 * \brief   MLX90614 (GY-906) en I2C1: lectura de temperatura de objeto y ambiente, una vez por EV_TICK_1S.
 */
#ifndef MLX90614_H
#define MLX90614_H

#include <stdint.h>
#include <stdbool.h>

#define MLX_ADDR   0x5Au

/** Se llama con los eventos tomados: ante EV_TICK_1S pide una lectura si no hay otra en curso. */
void mlx_paso(uint32_t ev);

/** Bajo consumo: deja de consultar el sensor. */
void mlx_detener(void);

/** true si la ultima lectura fue correcta (el sensor contesto y el CRC no se evalua). */
bool mlx_conectado(void);

/** Temperatura del objeto y ambiente en centesimas de grado C. */
int32_t mlx_objeto_cc(void);
int32_t mlx_ambiente_cc(void);

uint32_t mlx_errores(void);

#endif
