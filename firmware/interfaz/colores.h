/* Generado por herramientas/gen_fuente.py; no editar a mano. */
#ifndef COLORES_H
#define COLORES_H

#include <stdint.h>

/** Colores de la paleta. CAJ y OSC son el mismo verde oscuro (fondo de cajas / tinta). */
typedef enum {
    COL_NEG,
    COL_GLO,
    COL_CAJ,
    COL_OSC,
    COL_MED,
    COL_BRI,
    N_COLORES
} color_t;

#define PATRON_BYTES  1536u   /* 512 pixeles de un mismo color (multiplo de 3) */

/** Patron de PATRON_BYTES bytes del color pedido, en flash, para los rellenos por DMA. */
extern const uint8_t *const colores_patron[N_COLORES];

#endif
