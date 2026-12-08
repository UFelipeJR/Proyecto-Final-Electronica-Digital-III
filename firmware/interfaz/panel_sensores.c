/**
 * \file    panel_sensores.c
 * \brief   Pantalla de validación de sensores (480 x 320) sobre el motor de pantalla.
 */
#include <stdio.h>
#include <string.h>
#include "panel_sensores.h"
#include "config.h"
#include "sensores.h"
#include "interfaz/fondo.h"

#define N_FILAS    10u
#define X_NOMBRE   20u
#define X_ESTADO   140u
#define X_VALOR    210u
#define Y_FILA0    52u
#define Y_PASO     24u

/* ---------------- Elementos (el número es el orden de dibujo) ---------------- */
typedef enum {
    P_FONDO, P_TITULO, P_AYUDA,
    P_N0, P_N1, P_N2, P_N3, P_N4, P_N5, P_N6, P_N7, P_N8, P_N9,
    P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_E8, P_E9,
    P_V0, P_V1, P_V2, P_V3, P_V4, P_V5, P_V6, P_V7, P_V8, P_V9,
    P_PIE,
    N_P
} id_panel_t;

static char b_est[N_FILAS][8], b_val[N_FILAS][24], b_pie[40];

#define RECT(x_, y_, w_, h_, c_)   { .tipo = EL_RECT,  .x = (x_), .y = (y_), .w = (w_), .h = (h_), .color = (c_) }
#define TEXTO(x_, y_, f_, t_)      { .tipo = EL_TEXTO, .x = (x_), .y = (y_), .fuente = &(f_), .texto = (t_) }
#define IMAGEN(x_, y_, w_, h_, i_) { .tipo = EL_IMG,   .x = (x_), .y = (y_), .w = (w_), .h = (h_), .img = (i_) }

/** Las tres columnas de una fila: nombre fijo, estado y valor. */
#define FILA(i_, nombre_) \
    [P_N0 + (i_)] = TEXTO(X_NOMBRE, Y_FILA0 + Y_PASO * (i_), FUENTE_M_MED_GLO, nombre_), \
    [P_E0 + (i_)] = TEXTO(X_ESTADO, Y_FILA0 + Y_PASO * (i_), FUENTE_M_OSC_GLO, b_est[i_]), \
    [P_V0 + (i_)] = TEXTO(X_VALOR,  Y_FILA0 + Y_PASO * (i_), FUENTE_M_BRI_GLO, b_val[i_])

static elemento_t el[N_P] = {
    [P_FONDO]  = IMAGEN(0, 0, LCD_ANCHO, LCD_ALTO, fondo_px),
    [P_TITULO] = TEXTO(20, 16, FUENTE_M_BRI_NEG, "PANEL DE SENSORES"),
    [P_AYUDA]  = TEXTO(284, 16, FUENTE_M_MED_NEG, "PULSA=VOLVER"),
    FILA(0, "INA226   "),
    FILA(1, "BMI160   "),
    FILA(2, "MAX30102 "),
    FILA(3, "MLX90614 "),
    FILA(4, "DS3231   "),
    FILA(5, "GSR      "),
    FILA(6, "ENCODER  "),
    FILA(7, "ACTUAD.  "),
    FILA(8, "PPG      "),
    FILA(9, "BLUETOOTH"),
    [P_PIE]    = TEXTO(20, 296, FUENTE_M_BRI_NEG, b_pie),
};

const pantalla_t pantalla_panel_sensores = { el, N_P };

/* ---------------- Actualización de lo que se muestra ---------------- */
/** Si el texto nuevo es distinto del que hay, lo guarda y marca el elemento para redibujar. */
static void poner(uint8_t id, char *buf, const char *nuevo){
    if(strcmp(buf, nuevo) != 0){
        strcpy(buf, nuevo);
        pantalla_marcar(&pantalla_panel_sensores, id);
    }
}

/** Cambia la fuente de un texto y lo marca si era otra. */
static void poner_fuente(uint8_t id, const fuente_t *f){
    if(el[id].fuente != f){
        el[id].fuente = f;
        pantalla_marcar(&pantalla_panel_sensores, id);
    }
}

/** Una fila: OK brillante si el dispositivo responde, N/D apagado si no. */
static void fila(uint8_t i){
    char valor[24], t[28];
    bool ok = sensores_fila(i, valor, sizeof valor);
    snprintf(t, sizeof t, "%-5s", ok ? "OK" : "N/D");
    poner(P_E0 + i, b_est[i], t);
    poner_fuente(P_E0 + i, ok ? &FUENTE_M_BRI_GLO : &FUENTE_M_OSC_GLO);
    snprintf(t, sizeof t, "%-21.21s", ok ? valor : "");
    poner(P_V0 + i, b_val[i], t);
}

void panel_sensores_actualizar(void){
    char t[48], r[40];
    fila(0); fila(1); fila(2); fila(3); fila(4); fila(5); fila(6); fila(7); fila(8); fila(9);
    sensores_estres_texto(r, sizeof r);
    snprintf(t, sizeof t, "%-34.34s", r);
    poner(P_PIE, b_pie, t);
}
