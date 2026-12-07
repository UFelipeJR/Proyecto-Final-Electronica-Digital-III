#include "eventos.h"
#include "hardware/sync.h"

static volatile uint32_t pendientes;

void eventos_publicar(uint32_t mascara) {
    uint32_t estado = save_and_disable_interrupts();
    pendientes |= mascara;
    restore_interrupts(estado);
}

uint32_t eventos_tomar(void) {
    uint32_t estado = save_and_disable_interrupts();
    uint32_t copia = pendientes;
    pendientes = 0;
    restore_interrupts(estado);
    return copia;
}

void eventos_esperar(void) {
    uint32_t estado = save_and_disable_interrupts();
    if (pendientes == 0) {
        __wfi();   /* una IRQ pendiente despierta aunque este enmascarada */
    }
    restore_interrupts(estado);
}
