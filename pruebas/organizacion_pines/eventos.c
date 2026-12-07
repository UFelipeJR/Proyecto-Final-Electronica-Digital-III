/**
 * \file    eventos.c
 * \brief   Implementación de los eventos pendientes.
 */
#include "eventos.h"
#include "hardware/sync.h"

static volatile uint32_t pendientes = 0;

void eventos_publicar(uint32_t mascara){
    uint32_t estado = save_and_disable_interrupts(); //Si una interrupción cae entre el leer y el escribir, se pierde un evento
    pendientes |= mascara;
    restore_interrupts(estado);
}

uint32_t eventos_tomar(void){
    uint32_t estado = save_and_disable_interrupts();
    uint32_t copia = pendientes;
    pendientes = 0;
    restore_interrupts(estado);
    return copia;
}

void eventos_esperar(void){
    uint32_t estado = save_and_disable_interrupts();
    if(pendientes == 0){
        __wfi();    // una IRQ pendiente despierta aunque estén enmascaradas
    }
    restore_interrupts(estado);
}