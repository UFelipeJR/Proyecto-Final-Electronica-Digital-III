/**
 * \file    apagado.c
 * \brief   Implementación del apagado por batería agotada.
 */
#include "apagado.h"
#include "config.h"
#include "bateria.h"
#include "energia.h"
#include "reloj.h"
#include "drivers/i2c_irq.h"
#include "drivers/ili9488.h"
#include "interfaz/pantalla.h"
#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

typedef enum { AP_NORMAL, AP_AVISO, AP_APAGANDO } ap_estado_t;

static ap_estado_t estado;
static uint32_t    inicio_ms;     ///< Cuándo apareció el aviso

void apagado_init(void){
    estado = AP_NORMAL;
}

bool apagado_activo(void){
    return estado != AP_NORMAL;
}

/** Enmascara todas las interrupciones y duerme: solo un reinicio saca al sistema de aquí. */
static void detener(void){
    irq_set_mask_enabled(0xFFFFFFFFu, false);
    while(1){
        __wfi();
    }
}

void apagado_paso(uint32_t ahora_ms){
    switch(estado){
        case AP_NORMAL:
            if(bateria_critica()){
                if(energia_en_reposo()){
                    energia_apagar();                    // la pantalla ya está apagada: no hay nada que avisar
                    estado = AP_APAGANDO;
                }
                else{
                    pantalla_modo(PANTALLA_BATERIA_BAJA);
                    inicio_ms = ahora_ms;
                    estado    = AP_AVISO;
                }
            }
            break;

        case AP_AVISO:
            if(ahora_ms - inicio_ms >= APAGADO_AVISO_MS){
                energia_apagar();                        // energia_paso() duerme la pantalla y baja el reloj
                estado = AP_APAGANDO;
            }
            break;

        case AP_APAGANDO: {
            bool reloj_listo = reloj_es_bajo() || !REPOSO_RELOJ_BAJO || stdio_usb_connected();
            if(ili9488_estado() == LCD_DORMIDO && i2c_irq_inactivo() && reloj_listo){
                detener();
            }
            break;
        }
    }
}
