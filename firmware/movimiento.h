/**
 * \file    movimiento.h
 * \brief   Estado de actividad del brazo (quieto, caminando, moviendo el brazo) con el giroscopio y el acelerómetro.
 * \details Se evalúa una vez por segundo, con la lectura del giroscopio y la aceleración que ya tiene el sistema.
 *          Un movimiento fuerte del brazo se mantiene MOV_ESPERA_S segundos después de la última lectura brusca,
 *          porque la muestra es puntual y el artefacto del PPG y del GSR dura más que el movimiento. Mientras dura,
 *          las lecturas de pulso, SpO2, GSR y estrés se consideran no confiables.
 */
#ifndef MOVIMIENTO_H
#define MOVIMIENTO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MOV_QUIETO,       ///< Brazo en reposo: las lecturas fisiológicas son confiables
    MOV_CAMINANDO,    ///< Hay una caminata en curso
    MOV_BRAZO         ///< Movimiento fuerte del brazo: las lecturas fisiológicas no son confiables
} mov_estado_t;

/** Se llama una vez por segundo (con EV_TICK_1S, después de que el giroscopio leyó). */
void movimiento_segundo(void);

mov_estado_t movimiento_estado(void);

/** false mientras el movimiento del brazo estropea las mediciones del PPG y del GSR. */
bool movimiento_confiable(void);

/** true una sola vez cada vez que el brazo pasa de estar quieto a moverse (para avisar con una vibración). */
bool movimiento_nuevo_brusco(void);

#endif
