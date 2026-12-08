/**
 * \file    menu.h
 * \brief   Menú de modos: 6 pestañas con subsecciones, datos a los lados y cajas inferiores.
 * \details Navegar: el giro cambia de pestaña y el pulsador entra. Dentro: el giro cambia de
 *          subsección y el pulsador sale (en CONF cambia el interruptor; SALIR vuelve al inicio).
 */
#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include <stdbool.h>
#include "interfaz/pantalla.h"

extern const pantalla_t pantalla_menu;

typedef enum { MENU_NADA, MENU_SALIR, MENU_PANEL, MENU_AJUSTE } menu_res_t;   ///< MENU_PANEL: abrir el panel de sensores; MENU_AJUSTE: ajustar la hora

/** Deja el menú en modo navegar (en la última pestaña) y recalcula todo lo que muestra. */
void menu_abrir(void);

/** Un clic del encoder: +1 o -1. */
void menu_girar(int8_t paso);

/** Pulsación del encoder. Devuelve MENU_SALIR cuando se eligió SALIR en CONF y MENU_PANEL al pulsar la pestaña SENS y MENU_AJUSTE al pulsar AJUST dentro de HORA. */
menu_res_t menu_pulsar(void);

/** Recalcula los textos con los datos actuales y marca solo lo que cambió. */
void menu_refrescar(void);

/** Muestra u oculta el cursor parpadeante junto a las pestañas. */
void menu_cursor(bool encendido);

/** Interruptores de CONF (por defecto, todos encendidos). */
bool menu_ble_habilitado(void);
bool menu_buzzer_habilitado(void);
bool menu_vibra_habilitado(void);
/** Brillo de la luz de fondo elegido en CONF, en porcentaje (25, 50, 75 o 100). */
uint8_t menu_brillo_pct(void);

#endif
