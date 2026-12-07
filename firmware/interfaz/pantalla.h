/**
 * \file    pantalla.h
 * \brief   Motor de pantalla: cada pantalla es una lista de elementos y se dibuja uno por vez.
 * \details Cada elemento tiene un bit de "sucio". Cuando el display queda libre se dibuja el
 *          siguiente elemento sucio. Los textos se copian al dibujar, así que se pueden
 *          cambiar en cualquier momento: basta con volver a marcar el elemento.
 */
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>
#include <stdbool.h>
#include "interfaz/colores.h"
#include "interfaz/fuente.h"

#define PANTALLA_MAX_ELEMENTOS  64u    ///< Tamaño de la máscara de sucios

typedef enum { EL_RECT, EL_TEXTO, EL_IMG } tipo_el_t;

typedef struct {
    tipo_el_t       tipo;
    uint16_t        x, y;
    uint16_t        w, h;       ///< Solo EL_RECT y EL_IMG
    color_t         color;      ///< Solo EL_RECT
    const fuente_t *fuente;     ///< Solo EL_TEXTO
    const char     *texto;      ///< Solo EL_TEXTO: ancho fijo, rellenado con espacios
    const uint8_t  *img;        ///< Solo EL_IMG: píxeles de 3 bytes
} elemento_t;

typedef struct {
    elemento_t *el;
    uint8_t     n;
} pantalla_t;

/** Cambia de pantalla y marca todos sus elementos como sucios (publica EV_PANTALLA). */
void pantalla_mostrar(const pantalla_t *p);

/** Marca un elemento de la pantalla `p` para redibujarlo (se ignora si `p` no es la actual). Publica EV_PANTALLA. */
void pantalla_marcar(const pantalla_t *p, uint8_t id);

/** Dibuja el siguiente elemento sucio si el display está libre. Se llama con EV_PANTALLA y tras cada aviso del display. */
void pantalla_paso(void);

#endif
