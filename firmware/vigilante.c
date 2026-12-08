/**
 * \file    vigilante.c
 * \brief   Watchdog de hardware.
 */
#include "vigilante.h"
#include "config.h"
#include "eventos.h"
#include "hardware/watchdog.h"
#include "pico/time.h"

/** Corre en la IRQ de la alarma: solo avisa al ciclo principal y se repite. */
static int64_t vigilante_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    eventos_publicar(EV_VIGILANTE);
    return -(int64_t)VIGILANTE_MS * 1000;
}

void vigilante_iniciar(void){
    watchdog_enable(WDT_MS, true);                 // true: se detiene mientras se depura con el SWD
    add_alarm_in_ms(VIGILANTE_MS, vigilante_cb, NULL, true);
}

void vigilante_paso(void){
    watchdog_update();
}
