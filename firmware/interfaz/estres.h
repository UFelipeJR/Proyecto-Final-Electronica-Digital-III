/**
 * \file    estres.h
 * \brief   Sprite que se muestra en la pantalla de inicio cuando se detecta estrés (mismo tamaño que figura_px).
 */
#ifndef ESTRES_H
#define ESTRES_H

#include <stdint.h>
#include "figura.h"

#define ESTRES_IMG_ANCHO   FIGURA_ANCHO
#define ESTRES_IMG_ALTO    FIGURA_ALTO

extern const uint8_t estres_px[FIGURA_ANCHO * FIGURA_ALTO * 3];

#endif
