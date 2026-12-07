/* Generado por herramientas/gen_fuente.py; no editar a mano. */
#ifndef FUENTE_H
#define FUENTE_H

#include <stdint.h>

/** Una fuente: celdas de ancho x alto pixeles, 3 bytes por pixel. */
typedef struct {
    uint8_t ancho;
    uint8_t alto;
    const uint8_t *datos;    /* celdas seguidas, en el orden de CARACTERES */
    const uint8_t *indice;   /* ASCII -> numero de celda (0 = espacio si no lo tiene) */
} fuente_t;

extern const fuente_t FUENTE_TIT;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_ETQ;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_VAL;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_ERR;   /* celda de 12 x 16 */

#endif
