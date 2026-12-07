/**
 * \file    panel_sensores.h
 * \brief   Pantalla de validación: una fila por dispositivo (estado OK o N/D y su valor) y el resultado del modelo de estrés.
 */
#ifndef PANEL_SENSORES_H
#define PANEL_SENSORES_H

#include "interfaz/pantalla.h"

extern const pantalla_t pantalla_panel_sensores;

/** Vuelve a leer cada dispositivo, reformatea los textos y marca solo lo que cambió. */
void panel_sensores_actualizar(void);

#endif
