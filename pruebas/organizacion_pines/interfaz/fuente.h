/**
 * \file    fuente.h
 * \brief   Fuentes de la interfaz, ya convertidas a píxeles. Generado por herramientas/gen_fuente.py; no editar a mano.
 */
#ifndef FUENTE_H
#define FUENTE_H

#include <stdint.h>

#define FUENTE_GRIS_FONDO    0x00u   /* fondo con el que se generaron las fuentes */
#define FUENTE_GRIS_BARRA    0x30u   /* fondo con el que se generaron las fuentes */
#define FUENTE_GRIS_TARJETA  0x20u   /* fondo con el que se generaron las fuentes */

/** Una fuente: celdas de ancho x alto píxeles, 3 bytes por píxel. */
typedef struct {
    uint8_t ancho;
    uint8_t alto;
    const uint8_t *datos;    /* celdas seguidas, en el orden de sus caracteres */
    const uint8_t *indice;   /* ASCII -> número de celda (0 = espacio si no lo tiene) */
} fuente_t;

extern const fuente_t FUENTE_TITULO;   /* celda de 18 x 24 */
extern const fuente_t FUENTE_ETQ;   /* celda de 18 x 24 */
extern const fuente_t FUENTE_NUM_A;   /* celda de 36 x 48 */
extern const fuente_t FUENTE_NUM_B;   /* celda de 36 x 48 */
extern const fuente_t FUENTE_AYUDA;   /* celda de 12 x 16 */

#endif
