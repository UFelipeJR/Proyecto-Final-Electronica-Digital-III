/**
 * \file    interfaz.h
 * \brief   Controlador de la interfaz: decide qué pantalla se ve (inicio o menú).
 */
#ifndef INTERFAZ_H
#define INTERFAZ_H

#include <stdint.h>
#include <stdbool.h>

/** Arranca en la pantalla de inicio. Se llama antes de la sesión. */
void interfaz_iniciar(void);

/** Un clic del encoder: +1 o -1. En inicio no hace nada; en el menú navega. */
void interfaz_girar(int8_t paso);

/** Pulsación del encoder: en inicio abre el menú; en el menú entra, sale o vuelve al inicio. */
void interfaz_pulsar(void);

/** Cambió algún dato: actualiza la pantalla que se está viendo. */
void interfaz_datos(void);

/** Venció la espera por inactividad: vuelve del menú al inicio o duerme la pantalla. */
void interfaz_inactivo(void);

/** Toca cambiar el cursor parpadeante del menú. */
void interfaz_cursor(void);

/** Intenta el dormir o despertar pendiente. Se llama con EV_REPOSO y tras cada aviso del display, que es cuando puede quedar libre. */
void interfaz_paso(void);

/** Batería agotada: duerme la pantalla y la deja dormida (solo un reinicio la vuelve a encender). */
void interfaz_bajo_consumo(void);

#endif
