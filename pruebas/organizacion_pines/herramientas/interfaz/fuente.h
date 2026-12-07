/** Generado por herramientas/gen_fuente.py. No editar a mano. */
#ifndef FUENTE_H
#define FUENTE_H

#include <stdint.h>

/** Una fuente: celdas de ancho x alto píxeles, 3 bytes por píxel, en el orden de ORDEN. */
typedef struct {
    uint8_t ancho;
    uint8_t alto;
    const uint8_t *datos;
} fuente_t;

extern const fuente_t FUENTE_GRANDE;   /* celda de 30 x 40 */
extern const fuente_t FUENTE_PEQ;   /* celda de 12 x 16 */

/** Posición del carácter en las tablas (espacio si la fuente no lo tiene). */
uint8_t fuente_indice(char ch);

#endif
