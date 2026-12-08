/**
 * \file    inicio.c
 * \brief   Pantalla de inicio (480 x 320).
 */
#include <stdio.h>
#include <string.h>
#include "inicio.h"
#include "datos.h"
#include "config.h"
#include "interfaz/figura.h"
#include "interfaz/estres.h"
#include "interfaz/fondo.h"
#include "interfaz/iconos.h"

/* ---------------- Geometría ---------------- */
#define BARRA_X  130u   ///< Barra de batería: posición y ancho total
#define BARRA_Y  268u
#define BARRA_W  220u
#define BARRA_H  32u

/* ---------------- Elementos (el número es el orden de dibujo) ---------------- */
typedef enum {
    I_FONDO, I_LINEA, I_TICK_IZQ, I_TICK_DER,
    I_ICO_PASOS, I_PASOS, I_HORA, I_ICO_SOL,
    I_CAJA_DIA, I_DIA_SEM, I_ANIO, I_ANIO_BARRA,
    I_DIA, I_MES, I_SPRITE,
    I_CAJA_PWR, I_ICO_RAYO, I_PWR, I_BAR_LLENA, I_BAR_VACIA, I_BATERIA,
    I_AVISO,
    N_I
} id_inicio_t;

static char b_pasos[8], b_hora[8], b_dia_sem[8], b_anio[4], b_dia[4], b_mes[4], b_bateria[12], b_aviso[12];

#define RECT(x_, y_, w_, h_, c_)   { .tipo = EL_RECT,  .x = (x_), .y = (y_), .w = (w_), .h = (h_), .color = (c_) }
#define TEXTO(x_, y_, f_, t_)      { .tipo = EL_TEXTO, .x = (x_), .y = (y_), .fuente = &(f_), .texto = (t_) }
#define IMAGEN(x_, y_, w_, h_, i_) { .tipo = EL_IMG,   .x = (x_), .y = (y_), .w = (w_), .h = (h_), .img = (i_) }

static elemento_t el[N_I] = {
    [I_FONDO]      = IMAGEN(0, 0, LCD_ANCHO, LCD_ALTO, fondo_px),
    [I_LINEA]      = RECT(20, 40, 440, 3, COL_MED),
    [I_TICK_IZQ]   = RECT(20, 40, 3, 10, COL_MED),
    [I_TICK_DER]   = RECT(457, 40, 3, 10, COL_MED),
    [I_ICO_PASOS]  = IMAGEN(20, 8, ICONO_PASOS_ANCHO, ICONO_PASOS_ALTO, icono_pasos_px),
    [I_PASOS]      = TEXTO(54, 8, FUENTE_M_BRI_NEG, b_pasos),
    [I_HORA]       = TEXTO(364, 8, FUENTE_M_BRI_NEG, b_hora),
    [I_ICO_SOL]    = IMAGEN(432, 8, ICONO_SOL_ANCHO, ICONO_SOL_ALTO, icono_sol_px),
    [I_CAJA_DIA]   = RECT(20, 62, 60, 28, COL_BRI),
    [I_DIA_SEM]    = TEXTO(32, 68, FUENTE_M_NEG_BRI, b_dia_sem),
    [I_ANIO]       = TEXTO(22, 100, FUENTE_M_BRI_GLO, b_anio),
    [I_ANIO_BARRA] = RECT(22, 124, 28, 4, COL_BRI),
    [I_DIA]        = TEXTO(110, 56, FUENTE_XL_BRI_GLO, b_dia),
    [I_MES]        = TEXTO(110, 134, FUENTE_XL_BRI_GLO, b_mes),
    [I_SPRITE]     = IMAGEN(320, 48, FIGURA_ANCHO, FIGURA_ALTO, figura_px),
    [I_CAJA_PWR]   = RECT(20, 268, 100, 32, COL_CAJ),
    [I_ICO_RAYO]   = IMAGEN(28, 276, ICONO_RAYO_ANCHO, ICONO_RAYO_ALTO, icono_rayo_px),
    [I_PWR]        = TEXTO(56, 276, FUENTE_M_BRI_CAJ, "PWR"),
    [I_BAR_LLENA]  = RECT(BARRA_X, BARRA_Y, 0, BARRA_H, COL_BRI),
    [I_BAR_VACIA]  = RECT(BARRA_X, BARRA_Y, BARRA_W, BARRA_H, COL_CAJ),
    [I_BATERIA]    = TEXTO(362, 276, FUENTE_M_BRI_NEG, b_bateria),
    [I_AVISO]      = TEXTO(160, 8, FUENTE_M_BRI_NEG, b_aviso),
};

const pantalla_t pantalla_inicio = { el, N_I };

static const char *const DIAS[7] = { "LUN", "MAR", "MIE", "JUE", "VIE", "SAB", "DOM" };

/** Si el texto nuevo es distinto del que hay, lo guarda y marca el elemento para redibujar. */
static void poner(uint8_t id, char *buf, const char *nuevo){
    if(strcmp(buf, nuevo) != 0){
        strcpy(buf, nuevo);
        pantalla_marcar(&pantalla_inicio, id);
    }
}

void inicio_actualizar(void){
    char t[12];

    snprintf(t, sizeof t, "%-5u", (unsigned)datos.pasos);
    poner(I_PASOS, b_pasos, t);
    snprintf(t, sizeof t, "%02u:%02u", (unsigned)datos.hora, (unsigned)datos.minuto);
    poner(I_HORA, b_hora, t);
    poner(I_DIA_SEM, b_dia_sem, DIAS[datos.dia_sem % 7u]);
    snprintf(t, sizeof t, "%02u", (unsigned)datos.anio);
    poner(I_ANIO, b_anio, t);
    snprintf(t, sizeof t, "%02u", (unsigned)datos.dia);
    poner(I_DIA, b_dia, t);
    snprintf(t, sizeof t, "%02u", (unsigned)datos.mes);
    poner(I_MES, b_mes, t);
    snprintf(t, sizeof t, "%3u/100", (unsigned)datos.bateria);
    poner(I_BATERIA, b_bateria, t);
    static const char *const AVISOS[4] = { "          ", "MOVIMIENTO", "SENSOR  ? ", "BAT BAJA  " };
    poner(I_AVISO, b_aviso, AVISOS[datos.aviso & 3u]);

    const uint8_t *sprite = (datos.estres > 0) ? estres_px : figura_px;
    if(el[I_SPRITE].img != sprite){
        el[I_SPRITE].img = sprite;
        pantalla_marcar(&pantalla_inicio, I_SPRITE);
    }

    uint16_t lleno = (uint16_t)((datos.bateria > 100u ? 100u : datos.bateria) * BARRA_W / 100u);
    if(el[I_BAR_LLENA].w != lleno){
        el[I_BAR_LLENA].w = lleno;
        el[I_BAR_VACIA].x = (uint16_t)(BARRA_X + lleno);
        el[I_BAR_VACIA].w = (uint16_t)(BARRA_W - lleno);
        pantalla_marcar(&pantalla_inicio, I_BAR_LLENA);
        pantalla_marcar(&pantalla_inicio, I_BAR_VACIA);
    }
}
