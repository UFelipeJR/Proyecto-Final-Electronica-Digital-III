/**
 * \file    inicio.h
 * \brief   Pantalla de inicio: pasos, hora, fecha, batería y el sprite.
 */
#ifndef INICIO_H
#define INICIO_H

#include "interfaz/pantalla.h"

extern const pantalla_t pantalla_inicio;

/** Vuelve a formatear los textos y la barra con `datos` y marca lo que cambió. */
void inicio_actualizar(void);

#endif
