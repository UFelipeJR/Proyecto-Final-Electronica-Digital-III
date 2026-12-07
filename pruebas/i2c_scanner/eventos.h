#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>

/* Un bit por causa. Esta lista crece con cada driver. */
typedef enum {
    EV_I2C0       = 1u << 0,   /* termino un sondeo en el bus I2C0 */
    EV_I2C_PLAZO  = 1u << 1,   /* vencio el plazo de un sondeo */
    EV_LOG_FIN    = 1u << 2,   /* el DMA termino de enviar por la UART */
    EV_ESCANEO    = 1u << 3,   /* toca iniciar un escaneo nuevo */
    EV_I2C1       = 1u << 4    /* termino un sondeo en el bus I2C1 */
} evento_t;

void     eventos_publicar(uint32_t mascara);  /* desde ISR o main */
uint32_t eventos_tomar(void);                 /* devuelve y limpia, atomico */
void     eventos_esperar(void);               /* WFI solo si no hay nada pendiente */

#endif /* EVENTOS_H */
