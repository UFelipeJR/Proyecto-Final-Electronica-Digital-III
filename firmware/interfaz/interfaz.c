/**
 * \file    interfaz.c
 * \brief   Controlador de la interfaz: inicio <-> menú, inactividad y reposo de la pantalla.
 * \details Las esperas son alarmas que solo publican un evento. La de inactividad es una sola:
 *          cada toque del encoder apunta la hora, y al vencer la alarma se compara con esa hora
 *          y se reprograma lo que falte (así no hay que cancelarla ni se llena el pool de alarmas).
 */
#include <stdbool.h>
#include "interfaz.h"
#include "config.h"
#include "eventos.h"
#include "pico/time.h"
#include "drivers/ili9488.h"
#include "interfaz/inicio.h"
#include "interfaz/menu.h"
#include "interfaz/panel_sensores.h"
#include "interfaz/ajuste_hora.h"

typedef enum { ETAPA_INICIO, ETAPA_MENU, ETAPA_PANEL, ETAPA_AJUSTE, ETAPA_REPOSO } etapa_t;

static etapa_t etapa = ETAPA_INICIO;
static bool    quiere_dormir;      ///< Hay que dormir el display (aún no estaba libre)
static bool    quiere_despertar;   ///< Hay que despertar el display (aún no estaba dormido)
static bool    cursor_on;
static bool    bajo_consumo;       ///< Batería agotada: la pantalla queda dormida y ningún toque la despierta

/* Compartidos con las alarmas (corren en ISR): el main escribe y la ISR lee, o al revés. */
static volatile uint32_t ultima_actividad;   ///< time_us_32() del último toque del encoder
static volatile uint32_t limite_us;          ///< Cuánto puede pasar sin toques en la etapa actual
static volatile bool     inactividad_viva;   ///< Hay una alarma de inactividad programada
static volatile bool     cursor_pedido;      ///< El menú está a la vista: el cursor debe seguir parpadeando
static volatile bool     cursor_viva;        ///< Hay una alarma del cursor programada

/* ---------------- Alarmas ---------------- */
/** Si ya pasó el límite sin toques publica EV_INACTIVO; si no, pide que la llamen cuando falte. */
static int64_t inactividad_cb(alarm_id_t id, void *user_data){
    (void)id; (void)user_data;
    uint32_t transcurrido = time_us_32() - ultima_actividad;
    if(transcurrido >= limite_us){
        inactividad_viva = false;
        eventos_publicar(EV_INACTIVO);
        return 0;
    }
    return (int64_t)(limite_us - transcurrido);
}

/** Cada medio periodo avisa al main; se detiene sola cuando el menú deja de verse. */
static int64_t cursor_cb(alarm_id_t id, void *user_data){
    (void)id; (void)user_data;
    if(!cursor_pedido){
        cursor_viva = false;
        return 0;
    }
    eventos_publicar(EV_CURSOR);
    return -(int64_t)CURSOR_MS * 1000;
}

/** Programa la alarma de inactividad si no hay una corriendo. */
static void armar_inactividad(void){
    if(!inactividad_viva){
        inactividad_viva = (add_alarm_in_us(limite_us, inactividad_cb, NULL, true) >= 0);
    }
}

/** Anota que hubo un toque del encoder. */
static void hubo_actividad(void){
    ultima_actividad = time_us_32();
    armar_inactividad();
}

static void iniciar_cursor(void){
    cursor_pedido = true;
    if(!cursor_viva){
        cursor_viva = (add_alarm_in_ms(CURSOR_MS, cursor_cb, NULL, true) >= 0);
    }
}

/* ---------------- Cambios de etapa ---------------- */
static void ir_a_inicio(void){
    etapa = ETAPA_INICIO;
    limite_us = T_INICIO_A_REPOSO_MS * 1000u;
    cursor_pedido = false;
    inicio_actualizar();
    pantalla_mostrar(&pantalla_inicio);
}

static void ir_a_menu(void){
    etapa = ETAPA_MENU;
    limite_us = T_MENU_A_INICIO_MS * 1000u;
    cursor_on = true;
    menu_abrir();
    menu_cursor(true);
    pantalla_mostrar(&pantalla_menu);
    iniciar_cursor();
}

static void ir_a_panel(void){
    etapa = ETAPA_PANEL;
    limite_us = T_PANEL_A_INICIO_MS * 1000u;
    cursor_pedido = false;
    panel_sensores_actualizar();
    pantalla_mostrar(&pantalla_panel_sensores);
}

static void ir_a_ajuste(void){
    etapa = ETAPA_AJUSTE;
    limite_us = T_PANEL_A_INICIO_MS * 1000u;
    cursor_pedido = false;
    ajuste_hora_abrir();
    pantalla_mostrar(&pantalla_ajuste_hora);
}

/** Si la pantalla estaba dormida, este toque solo la despierta. Devuelve true si lo consumió. */
static bool despertar_si_dormida(void){
    if(etapa != ETAPA_REPOSO){
        return false;
    }
    etapa = ETAPA_INICIO;
    limite_us = T_INICIO_A_REPOSO_MS * 1000u;
    quiere_dormir = false;
    quiere_despertar = true;
    eventos_publicar(EV_REPOSO);
    hubo_actividad();
    return true;
}

/* ---------------- API ---------------- */
void interfaz_iniciar(void){
    ir_a_inicio();
    hubo_actividad();
}

void interfaz_girar(int8_t paso){
    if(bajo_consumo || despertar_si_dormida()){
        return;
    }
    hubo_actividad();
    if(etapa == ETAPA_MENU){
        menu_girar(paso);
    }
    else if(etapa == ETAPA_AJUSTE){
        ajuste_hora_girar(paso);
    }
}

void interfaz_pulsar(void){
    if(bajo_consumo || despertar_si_dormida()){
        return;
    }
    hubo_actividad();
    if((etapa == ETAPA_INICIO) || (etapa == ETAPA_PANEL)){
        ir_a_menu();                       // desde el panel, el pulsador vuelve al menú
    }
    else if(etapa == ETAPA_AJUSTE){
        if(ajuste_hora_pulsar()){
            ir_a_menu();                   // guardó o canceló: de vuelta al menú
        }
    }
    else{
        menu_res_t res = menu_pulsar();
        ili9488_brillo(menu_brillo_pct());        // por si se cambió el brillo en CONF
        if(res == MENU_SALIR){
            ir_a_inicio();
        }
        else if(res == MENU_PANEL){
            ir_a_panel();
        }
        else if(res == MENU_AJUSTE){
            ir_a_ajuste();
        }
    }
}

void interfaz_datos(void){
    if(etapa == ETAPA_MENU){
        menu_refrescar();
    }
    else if(etapa == ETAPA_PANEL){
        panel_sensores_actualizar();
    }
    else if(etapa == ETAPA_INICIO){
        inicio_actualizar();
    }
}

void interfaz_inactivo(void){
    if(time_us_32() - ultima_actividad < limite_us){
        armar_inactividad();               // hubo un toque justo antes de vencer: se vuelve a esperar
    }
    else if((etapa == ETAPA_MENU) || (etapa == ETAPA_PANEL) || (etapa == ETAPA_AJUSTE)){
        ir_a_inicio();
        ultima_actividad = time_us_32();   // la etapa nueva cuenta desde ahora
        armar_inactividad();
    }
    else if(etapa == ETAPA_INICIO){
        etapa = ETAPA_REPOSO;
        quiere_dormir = true;              // sin alarma: solo un toque la despierta
        eventos_publicar(EV_REPOSO);
    }
}

void interfaz_cursor(void){
    if(etapa == ETAPA_MENU){
        cursor_on = !cursor_on;
        menu_cursor(cursor_on);
    }
}

void interfaz_bajo_consumo(void){
    bajo_consumo = true;
    etapa = ETAPA_REPOSO;
    quiere_despertar = false;
    quiere_dormir = true;
    eventos_publicar(EV_REPOSO);
}

void interfaz_paso(void){
    lcd_estado_t estado = ili9488_estado();
    if(quiere_dormir && ili9488_dormir()){
        quiere_dormir = false;
    }
    if(quiere_despertar && estado == LCD_DORMIDO && ili9488_despertar()){
        quiere_despertar = false;
    }
    else if(quiere_despertar && estado == LCD_LISTO){
        quiere_despertar = false;          // nunca llegó a dormirse: no hay nada que despertar
    }
}
