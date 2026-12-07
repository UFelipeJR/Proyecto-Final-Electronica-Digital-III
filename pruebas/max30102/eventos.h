#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>

/* Un bit por causa. Esta lista crece con cada driver. */
typedef enum {
    EV_I2C0        = 1u << 0,   /* el bus I2C0 tiene trabajo: termino una transaccion o hay una nueva */
    EV_I2C_PLAZO   = 1u << 1,   /* vencio el plazo de una transaccion I2C */
    EV_MAX_INT     = 1u << 2,   /* el MAX30102 bajo su pin INT */
    EV_MAX_TIMER   = 1u << 3,   /* vencio la espera del reset del MAX30102 */
    EV_MAX_MUESTRA = 1u << 4    /* hay una muestra del lote por procesar */
} evento_t;

void     eventos_publicar(uint32_t mascara);  /* desde ISR o main */
uint32_t eventos_tomar(void);                 /* devuelve y limpia, atomico */
void     eventos_esperar(void);               /* WFI solo si no hay nada pendiente */

#endif /* EVENTOS_H */
