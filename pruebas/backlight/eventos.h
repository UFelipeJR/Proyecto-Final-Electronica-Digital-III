#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>

typedef enum {
    EV_SERIAL = 1u << 0  /* llego algo por el puerto serie */
} evento_t;

void     eventos_publicar(uint32_t mascara);  /* desde ISR o main */
uint32_t eventos_tomar(void);                 /* devuelve y limpia, atomico */
void     eventos_esperar(void);               /* WFI solo si no hay nada pendiente */

#endif /* EVENTOS_H */
