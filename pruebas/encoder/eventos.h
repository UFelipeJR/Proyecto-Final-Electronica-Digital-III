#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>

/* Un bit por causa. Esta lista crece con cada driver. */
typedef enum {
    EV_ENC  = 1u << 0    /* hay eventos del encoder en su buzon */
} evento_t;

void     eventos_publicar(uint32_t mascara);  /* desde ISR o main */
uint32_t eventos_tomar(void);                 /* devuelve y limpia, atomico */
void     eventos_esperar(void);               /* WFI solo si no hay nada pendiente */

#endif /* EVENTOS_H */
