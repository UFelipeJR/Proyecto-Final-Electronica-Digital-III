/**
 * \file    main.c
 * \brief   Pip-Boy, paso 5: inicio, menú, inactividad y cursor.
 * \details Prueba: el pulsador abre el menú desde el inicio; el giro cambia de pestaña o de subsección.
 *          SALIR (pestaña CONF) vuelve al inicio; sin tocar el encoder, el menú vuelve al inicio
 *          y luego la pantalla se duerme (cualquier giro o pulsación la despierta). Datos de prueba.
 *          El ciclo principal solo tiene ifs: uno por evento, como en Ejemplo_Polling+IRQ.
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "config.h"
#include "datos.h"
#include "eventos.h"
#include "drivers/encoder.h"
#include "drivers/ili9488.h"
#include "interfaz/pantalla.h"
#include "interfaz/interfaz.h"

int main(void){
    stdio_init_all();
    encoder_init();
    ili9488_iniciar();
    interfaz_iniciar();
    printf("Pip-Boy: listo\n");

    while(true){
        if(eventos_atender(EV_LCD_TIMER)){
            ili9488_paso(EV_LCD_TIMER);
            interfaz_paso();
            pantalla_paso();
        }
        if(eventos_atender(EV_PANTALLA_FIN)){
            ili9488_paso(EV_PANTALLA_FIN);
            interfaz_paso();
            pantalla_paso();
        }
        if(eventos_atender(EV_ENCODER_GIRO)){
            int8_t paso;
            if(encoder_procesar(&paso)){
                interfaz_girar(paso);
            }
        }
        if(eventos_atender(EV_BOTON_BORDE)){
            if(encoder_boton_procesar(EV_BOTON_BORDE)){
                interfaz_pulsar();
            }
        }
        if(eventos_atender(EV_BOTON_TIMER)){
            if(encoder_boton_procesar(EV_BOTON_TIMER)){
                interfaz_pulsar();
            }
        }
        if(eventos_atender(EV_DATOS)){
            interfaz_datos();
        }
        if(eventos_atender(EV_INACTIVO)){
            interfaz_inactivo();
        }
        if(eventos_atender(EV_CURSOR)){
            interfaz_cursor();
        }
        if(eventos_atender(EV_REPOSO)){
            interfaz_paso();
        }
        if(eventos_atender(EV_PANTALLA)){
            pantalla_paso();
        }
        eventos_esperar();
    }
}
