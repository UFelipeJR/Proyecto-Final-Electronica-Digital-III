/**
 * \file    ajuste_hora.c
 * \brief   Ajuste de fecha y hora (480 x 320) sobre el motor de pantalla.
 */
#include <stdio.h>
#include <string.h>
#include "ajuste_hora.h"
#include "config.h"
#include "drivers/ds3231.h"
#include "interfaz/fondo.h"

#define N_CAMPOS     5u        ///< hora, minuto, día, mes, año; el sexto paso es GUARDAR / CANCELAR
#define PASO_CONFIRMAR  N_CAMPOS
#define ANIO_MIN     2025u
#define ANIO_MAX     2099u
#define X_NOMBRE     20u
#define X_VALOR      170u
#define Y_FILA0      60u
#define Y_PASO       28u

typedef enum {
    A_FONDO, A_TITULO, A_AYUDA,
    A_N0, A_N1, A_N2, A_N3, A_N4, A_N5,
    A_V0, A_V1, A_V2, A_V3, A_V4, A_V5,
    A_PIE,
    N_A
} id_ajuste_t;

static char b_val[N_CAMPOS + 1u][16], b_pie[24];

#define TEXTO(x_, y_, f_, t_)      { .tipo = EL_TEXTO, .x = (x_), .y = (y_), .fuente = &(f_), .texto = (t_) }
#define IMAGEN(x_, y_, w_, h_, i_) { .tipo = EL_IMG,   .x = (x_), .y = (y_), .w = (w_), .h = (h_), .img = (i_) }
#define FILA(i_, nombre_) \
    [A_N0 + (i_)] = TEXTO(X_NOMBRE, Y_FILA0 + Y_PASO * (i_), FUENTE_M_MED_GLO, nombre_), \
    [A_V0 + (i_)] = TEXTO(X_VALOR,  Y_FILA0 + Y_PASO * (i_), FUENTE_M_OSC_GLO, b_val[i_])

static elemento_t el[N_A] = {
    [A_FONDO]  = IMAGEN(0, 0, LCD_ANCHO, LCD_ALTO, fondo_px),
    [A_TITULO] = TEXTO(20, 16, FUENTE_M_BRI_NEG, "AJUSTAR HORA"),
    [A_AYUDA]  = TEXTO(300, 16, FUENTE_M_MED_NEG, "GIRA Y PULSA"),
    FILA(0, "HORA    "),
    FILA(1, "MINUTO  "),
    FILA(2, "DIA     "),
    FILA(3, "MES     "),
    FILA(4, "ANIO    "),
    FILA(5, "ACCION  "),
    [A_PIE]    = TEXTO(20, 240, FUENTE_M_BRI_NEG, b_pie),
};

const pantalla_t pantalla_ajuste_hora = { el, N_A };

/* ---------------- Estado ---------------- */
static uint8_t  paso;                    ///< Campo que se está cambiando (0 a 5)
static uint8_t  hh, mm, dd, mes;
static uint16_t anio;
static bool     guardar = true;          ///< En el último paso: true = GUARDAR, false = CANCELAR

/* ---------------- Actualización de lo que se muestra ---------------- */
static void poner(uint8_t id, char *buf, const char *nuevo){
    if(strcmp(buf, nuevo) != 0){
        strcpy(buf, nuevo);
        pantalla_marcar(&pantalla_ajuste_hora, id);
    }
}

static void poner_fuente(uint8_t id, const fuente_t *f){
    if(el[id].fuente != f){
        el[id].fuente = f;
        pantalla_marcar(&pantalla_ajuste_hora, id);
    }
}

/** Valor del campo i: el elegido va en brillo y entre corchetes; los demás, apagados. */
static void poner_campo(uint8_t i, unsigned valor){
    char t[16];
    bool activo = (i == paso);
    snprintf(t, sizeof t, "%c%4u%c  ", activo ? '[' : ' ', valor, activo ? ']' : ' ');
    poner(A_V0 + i, b_val[i], t);
    poner_fuente(A_V0 + i, activo ? &FUENTE_M_BRI_GLO : &FUENTE_M_OSC_GLO);
}

static void refrescar(void){
    char t[24];
    poner_campo(0, hh);
    poner_campo(1, mm);
    poner_campo(2, dd);
    poner_campo(3, mes);
    poner_campo(4, anio);

    bool activo = (paso == PASO_CONFIRMAR);
    snprintf(t, sizeof t, "%c%-8s%c", activo ? '[' : ' ', guardar ? "GUARDAR" : "CANCELAR", activo ? ']' : ' ');
    poner(A_V5, b_val[PASO_CONFIRMAR], t);
    poner_fuente(A_V5, activo ? &FUENTE_M_BRI_GLO : &FUENTE_M_OSC_GLO);

    snprintf(t, sizeof t, "%02u:%02u  %02u/%02u/%04u", (unsigned)hh, (unsigned)mm, (unsigned)dd, (unsigned)mes, (unsigned)anio);
    poner(A_PIE, b_pie, t);
}

/** El día no puede pasar de los que tiene el mes y año elegidos. */
static void limitar_dia(void){
    uint8_t maximo = ds3231_dias_del_mes(anio, mes);
    if(dd > maximo){
        dd = maximo;
    }
    if(dd < 1u){
        dd = 1u;
    }
}

/* ---------------- API ---------------- */
void ajuste_hora_abrir(void){
    if(ds3231_conectado()){
        rtc_hora_t h = ds3231_hora();
        hh = h.hora;
        mm = h.minuto;
        dd = h.dia;
        mes = h.mes;
        anio = h.anio;
    }
    else{
        hh = RTC_BUILD_HORA;
        mm = RTC_BUILD_MIN;
        dd = RTC_BUILD_DIA;
        mes = RTC_BUILD_MES;
        anio = RTC_BUILD_ANIO;
    }
    if((mes < 1u) || (mes > 12u)){
        mes = 1u;
    }
    if(anio < ANIO_MIN){
        anio = ANIO_MIN;
    }
    if(anio > ANIO_MAX){
        anio = ANIO_MAX;
    }
    limitar_dia();
    paso = 0;
    guardar = true;
    refrescar();
}

void ajuste_hora_girar(int8_t d){
    if(paso == 0u){
        hh = (uint8_t)((hh + 24 + d) % 24);
    }
    else if(paso == 1u){
        mm = (uint8_t)((mm + 60 + d) % 60);
    }
    else if(paso == 2u){
        uint8_t n = ds3231_dias_del_mes(anio, mes);
        dd = (uint8_t)((dd - 1 + n + d) % n + 1);
    }
    else if(paso == 3u){
        mes = (uint8_t)((mes - 1 + 12 + d) % 12 + 1);
        limitar_dia();
    }
    else if(paso == 4u){
        anio = (uint16_t)(ANIO_MIN + (anio - ANIO_MIN + (ANIO_MAX - ANIO_MIN + 1u) + d) % (ANIO_MAX - ANIO_MIN + 1u));
        limitar_dia();                     // un 29 de febrero puede dejar de existir
    }
    else{
        guardar = !guardar;
    }
    refrescar();
}

bool ajuste_hora_pulsar(void){
    if(paso < PASO_CONFIRMAR){
        paso++;
        refrescar();
        return false;
    }
    if(guardar){
        rtc_hora_t h = { .hora = hh, .minuto = mm, .segundo = 0, .dia = dd, .mes = mes, .anio = anio };
        ds3231_ajustar(&h);
    }
    return true;
}
