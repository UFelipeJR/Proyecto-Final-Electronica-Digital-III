/**
 * \file    energia.c
 * \brief   Implementación de la gestión de energía.
 */
#include "energia.h"
#include <stdio.h>
#include "config.h"
#include "caminata/marcha.h"
#include "drivers/ili9488.h"
#include "reloj.h"

static bool     reposo;          ///< Estado pedido: true = reposo
static bool     consulta;        ///< La pantalla está encendida solo porque el usuario la despertó
static uint32_t ult_toque_ms;    ///< Último toque durante la consulta
static uint32_t entrada_ms;      ///< Cuándo se decidió entrar en reposo (para medir la latencia)
static bool     midiendo;        ///< Falta reportar la latencia de entrada
static bool     apagando;        ///< Apagado por batería baja: el reposo ya no se levanta

void energia_init(uint32_t ahora_ms){
    reposo       = false;
    consulta     = false;
    ult_toque_ms = ahora_ms;
    midiendo     = false;
    apagando     = false;
}

void energia_apagar(void){
    apagando = true;
    reposo   = true;
    consulta = false;
    midiendo = false;
}

bool energia_toque(uint32_t ahora_ms){
    if(apagando){
        return true;                             // apagado definitivo: el toque no hace nada
    }
    if(reposo){
        reposo       = false;                    // despierta solo la pantalla
        consulta     = true;
        ult_toque_ms = ahora_ms;
        return true;                             // este toque no es una orden
    }
    if(consulta){
        ult_toque_ms = ahora_ms;                 // mientras consulta, cada toque alarga la consulta
    }
    return false;
}

void energia_paso(uint32_t ahora_ms){
    if(apagando){
        // reposo definitivo: no se decide nada
    }
    else if(marcha_caminando()){
        reposo   = false;                        // hay caminata: todo encendido
        consulta = false;
    }
    else if(!reposo){
        bool inactivo = (ahora_ms - marcha_fin_ms()) > REPOSO_INACTIVIDAD_MS;
        bool sin_consulta = !consulta || (ahora_ms - ult_toque_ms) > REPOSO_CONSULTA_MS;
        if(inactivo && sin_consulta){
            reposo     = true;
            consulta   = false;
            entrada_ms = ahora_ms;
            midiendo   = true;
        }
    }

    /* El display sigue lo pedido apenas quede libre */
    lcd_estado_t lcd = ili9488_estado();
    if(reposo && lcd == LCD_LISTO){
        ili9488_dormir();
    }
    else if(!reposo && lcd == LCD_DORMIDO && reloj_normal()){
        ili9488_despertar();                     // el reloj ya está a velocidad normal
    }
    else if(reposo && lcd == LCD_DORMIDO){
        reloj_bajo();                            // pantalla apagada y nada en curso: se baja el reloj
    }

    if(midiendo && lcd == LCD_DORMIDO){
        midiendo = false;
#if MODO_DEPURACION
        printf("reposo: inactivo %lu ms, latencia de entrada %lu ms\n",
               (unsigned long)(entrada_ms - marcha_fin_ms()), (unsigned long)(ahora_ms - entrada_ms));
#endif
    }
}

bool energia_en_reposo(void){
    return reposo;
}
