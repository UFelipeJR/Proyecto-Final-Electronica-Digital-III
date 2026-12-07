/**
 * \file    eventos.h
 * \brief   Eventos pendientes entre las ISR y el ciclo principal.
 */
#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>
#include <stdbool.h>

/** Cada evento es un bit. La ISR (o el callback de una alarma) lo publica y el main lo atiende. */
typedef enum {
    EV_ENCODER_GIRO = 1u << 0,   ///< El encoder giró (hay muestras en su cola)
    EV_BOTON_BORDE  = 1u << 1,   ///< El pulsador cambió de nivel: inicia el antirrebote
    EV_BOTON_TIMER  = 1u << 2,   ///< Venció el tiempo de antirrebote del pulsador
    EV_PANTALLA_FIN = 1u << 3,   ///< Terminó una transferencia a la pantalla (o hay que revisar el SPI)
    EV_LCD_TIMER    = 1u << 4,   ///< Venció una espera del arranque o del reposo del display
    EV_DATOS        = 1u << 5,   ///< Cambió algún dato que muestra la interfaz
    EV_INACTIVO     = 1u << 6,   ///< Venció una espera por inactividad: toca revisarla
    EV_CURSOR       = 1u << 7,   ///< Toca cambiar el cursor parpadeante del menú
    EV_PANTALLA     = 1u << 8,   ///< Hay elementos de la pantalla por dibujar
    EV_REPOSO       = 1u << 9    ///< Se pidió dormir o despertar la pantalla
} evento_t;

/** Publica uno o varios eventos. Se puede llamar desde una ISR. */
void eventos_publicar(uint32_t mascara);

/** Si el evento está pendiente lo limpia y devuelve true (prueba y limpia de forma atómica). */
bool eventos_atender(uint32_t evento);

/** Duerme hasta la próxima interrupción, solo si no hay eventos pendientes. */
void eventos_esperar(void);

#endif
