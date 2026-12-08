/**
 * \file    alerta_bat.h
 * \brief   Avisos sonoros y hápticos con el buzzer, el motor y los LEDs: batería baja y otros eventos. No espera nada:
 *          cada paso del patrón lo marca una alarma.
 * \details Batería: tres niveles que solo se avisan al bajar (una vez cada uno): BAJA, CRITICA y AGOTADA. Si no hay batería
 *          conectada (el equipo está en USB y el INA226 mide casi 0 V) no se avisa nada. Otros eventos (estrés, Bluetooth,
 *          sensor caído, "quédate quieto") se piden con alerta_lanzar(). Mientras suena un patrón no entra otro.
 *          Los patrones y sus tiempos están en config.h.
 */
#ifndef ALERTA_BAT_H
#define ALERTA_BAT_H

#include <stdbool.h>

typedef enum {
    BAT_NORMAL,      ///< Carga suficiente (o sin batería conectada)
    BAT_BAJA,        ///< Hasta BAT_AVISO_BAJA_PCT
    BAT_CRITICA,     ///< Hasta BAT_AVISO_CRITICA_PCT
    BAT_AGOTADA      ///< 0 %, o tensión por celda bajo el corte
} bat_nivel_t;

/** Eventos que se avisan fuera de la batería. */
typedef enum {
    ALERTA_ESTRES,          ///< Se detectó estrés: pitido y dos vibraciones
    ALERTA_BLE_CONECTA,     ///< Bluetooth conectado: un pitido corto
    ALERTA_BLE_DESCONECTA,  ///< Bluetooth desconectado: un pitido largo
    ALERTA_SENSOR,          ///< Un sensor dejó de responder: dos pitidos largos
    ALERTA_QUIETO           ///< Movimiento fuerte con el dedo en el sensor: una vibración
} alerta_t;

/** Se llama con EV_BAT_LISTA (ya con el % recalculado): si el nivel bajó, empieza el patrón de ese nivel. */
void alerta_bat_revisar(void);

/** Pide el patrón de un evento. No hace nada si ya suena otro, o si se está en bajo consumo. */
void alerta_lanzar(alerta_t a);

/** Se llama con EV_ALERTA: pasa al siguiente paso del patrón o lo termina. */
void alerta_bat_paso(void);

/** true mientras suena un patrón que usa los LEDs (los LEDs del Bluetooth se quedan quietos mientras tanto). */
bool alerta_bat_activa(void);

bat_nivel_t alerta_bat_nivel(void);

#endif
