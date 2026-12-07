/* Generado por herramientas/gen_fuente.py; no editar a mano. */
#ifndef FUENTE_H
#define FUENTE_H

#include <stdint.h>

/** Una fuente: celdas de ancho x alto pixeles, 3 bytes por pixel. */
typedef struct {
    uint8_t ancho;
    uint8_t alto;
    const uint8_t *datos;    /* celdas seguidas, en el orden de sus caracteres */
    const uint8_t *indice;   /* ASCII -> numero de celda (0 = espacio si no lo tiene) */
} fuente_t;

/* FUENTE_<tamano>_<tinta>_<fondo>: P/M/G/XL = celda de 6x8, 12x16, 18x24, 54x72;
   BRI/MED/OSC = verde brillo, medio, oscuro; NEG = negro, CAJ = fondo de las cajas. */
extern const fuente_t FUENTE_P_MED_CAJ;   /* celda de 6 x 8 */
extern const fuente_t FUENTE_M_BRI_NEG;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_MED_NEG;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_BRI_CAJ;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_NEG_BRI;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_BRI_GLO;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_MED_GLO;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_M_OSC_GLO;   /* celda de 12 x 16 */
extern const fuente_t FUENTE_G_BRI_GLO;   /* celda de 18 x 24 */
extern const fuente_t FUENTE_XL_BRI_GLO;   /* celda de 54 x 72 */

#endif
