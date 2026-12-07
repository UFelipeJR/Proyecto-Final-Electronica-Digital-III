/**
 * \file    bmi160.h
 * \brief   Driver del acelerómetro BMI160 (polling + IRQs, sobre i2c_irq).
 */
#ifndef BMI160_H
#define BMI160_H

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

/** Estados de la máquina del driver. */
typedef enum {
    IMU_APAGADA,     ///< 0: aún no se ha iniciado
    IMU_ARRANQUE,    ///< 1: comando de modo normal en vuelo
    IMU_ESPERA,      ///< 2: esperando a que el sensor se estabilice
    IMU_CONFIG,      ///< 3: escribiendo la tabla de configuración
    IMU_LISTA,       ///< 4: configurado
    IMU_FALLO,       ///< 5: un paso falló
    IMU_VERIFICA     ///< 6: comprobando que el acelerómetro quedó en modo normal
} imu_estado_t;

/** Una muestra del acelerómetro: 16 bits por eje (con ±4 g, 8192 equivale a 1 g). */
typedef struct {
    int16_t x, y, z;     ///< Aceleración en cada eje
} imu_muestra_t;

/** Lo que se lee de la FIFO en cada aviso de INT1: IMU_FRAMES_WM muestras seguidas. */
typedef struct {
    imu_muestra_t m[IMU_FRAMES_WM];     ///< Muestras del lote, de la más antigua a la más reciente
} imu_lote_t;

/** Arranca la configuración del sensor. Llamar después de i2c_irq_init(). */
void imu_iniciar(void);

/** Procesa eventos del driver. Llamar desde el loop con los eventos tomados. */
void imu_paso(uint32_t ev);

/** Estado actual de la máquina de arranque. */
imu_estado_t imu_estado(void);

/** Saca el lote más antiguo. Devuelve false si no hay. Si quedan más, vuelve a publicar EV_IMU_LOTE. */
bool imu_lote_leer(imu_lote_t *dst);

/** Lotes descartados porque el consumidor no alcanzó a leerlos. */
uint32_t imu_lotes_perdidos(void);

#endif