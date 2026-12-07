/**
 * \file    pantalla.c
 * \brief   Implementación de la interfaz gráfica de CalCamino (480 x 320, horizontal).
 *
 * Distribución (las dos pantallas comparten la misma estructura):
 * \verbatim
 *  +--------------------------------------------------+  y = 0
 *  | TITULO                              BAT  100%    |  barra, alto 48
 *  +--------------------------------------------------+
 *  |  +--------------------+  +--------------------+  |  y = 64
 *  |  | ETIQUETA           |  | ETIQUETA           |  |
 *  |  |                    |  |                    |  |
 *  |  |            NUMERO  |  |            NUMERO  |  |  tarjetas 216 x 184
 *  |  |              unidad|  |              unidad|  |
 *  |  +====================+  +--------------------+  |  barra de selección (config)
 *  |              instrucciones                       |
 *  +--------------------------------------------------+  y = 320
 * \endverbatim
 */
#include "pantalla.h"
#include <stdbool.h>
#include <stddef.h>
#include "config.h"
#include "drivers/ili9488.h"
#include "interfaz/fuente.h"

/* ---------------- Geometría ---------------- */
#define BARRA_H     48u                          ///< Alto de la barra superior
#define TEXTO_BARRA_Y 12u                        ///< Texto de 24 px centrado en la barra
#define TARJ_Y      64u                          ///< Borde superior de las tarjetas
#define TARJ_W      216u
#define TARJ_H      184u
#define TARJ1_X     16u                          ///< Tarjeta izquierda
#define TARJ2_X     248u                         ///< Tarjeta derecha (16 + 216 + 16)
#define ETQ_DX      16u                          ///< Margen interno de la etiqueta
#define ETQ_Y       (TARJ_Y + 16u)
#define NUM_Y       (TARJ_Y + 80u)               ///< Números grandes (48 px de alto)
#define NUM_DER     18u                          ///< Margen derecho de los números
#define SEL_H       6u                           ///< Alto de la barra de selección
#define SEL_Y       (TARJ_Y + TARJ_H - SEL_H)
#define GRIS_SELECCION 0xFFu                     ///< Barra del campo seleccionado (blanca)

/** x para que n celdas de 36 px queden alineadas a la derecha de la tarjeta que empieza en tx. */
#define NUM_X(tx, n)  ((tx) + TARJ_W - NUM_DER - (n) * 36u)

/** Un elemento de la pantalla: rectángulo gris (f == NULL) o texto. */
typedef struct {
    uint16_t        x, y;
    uint16_t        w, h;      ///< Solo rectángulos
    uint8_t         gris;      ///< Solo rectángulos
    const fuente_t *f;         ///< NULL = rectángulo
    const char     *txt;       ///< Texto fijo; NULL si se arma al dibujar
} elem_t;

#define RECT(x, y, w, h, g)   { (x), (y), (w), (h), (g), NULL, NULL }
#define TEXTO(x, y, f, t)     { (x), (y), 0u, 0u, 0u, &(f), (t) }

/* ---------------- Pantalla de sesión ---------------- */
enum {
    S_FONDO = 0, S_BARRA, S_TITULO, S_BAT_ETQ, S_BAT,
    S_TARJ1, S_TARJ2, S_ETQ_PASOS, S_ETQ_KCAL, S_PASOS, S_KCAL, S_UNI_KCAL, S_DIST,
    S_AYUDA,
    S_VOLT,              // depuración: tensión de la batería
    S_CORR,              // depuración: corriente
    S_N
};

static const elem_t elem_sesion[S_N] = {
    [S_FONDO]     = RECT(0, 0, LCD_ANCHO, LCD_ALTO, FUENTE_GRIS_FONDO),
    [S_BARRA]     = RECT(0, 0, LCD_ANCHO, BARRA_H, FUENTE_GRIS_BARRA),
    [S_TITULO]    = TEXTO(16, TEXTO_BARRA_Y, FUENTE_TITULO, "CALCAMINO"),
    [S_BAT_ETQ]   = TEXTO(320, TEXTO_BARRA_Y, FUENTE_TITULO, "BAT"),
    [S_BAT]       = TEXTO(392, TEXTO_BARRA_Y, FUENTE_TITULO, NULL),
    [S_TARJ1]     = RECT(TARJ1_X, TARJ_Y, TARJ_W, TARJ_H, FUENTE_GRIS_TARJETA),
    [S_TARJ2]     = RECT(TARJ2_X, TARJ_Y, TARJ_W, TARJ_H, FUENTE_GRIS_TARJETA),
    [S_ETQ_PASOS] = TEXTO(TARJ1_X + ETQ_DX, ETQ_Y, FUENTE_ETQ, "PASOS"),
    [S_ETQ_KCAL]  = TEXTO(TARJ2_X + ETQ_DX, ETQ_Y, FUENTE_ETQ, "CALORIAS"),
    [S_PASOS]     = TEXTO(NUM_X(TARJ1_X, 5u), NUM_Y, FUENTE_NUM_A, NULL),
    [S_KCAL]      = TEXTO(NUM_X(TARJ2_X, 4u), NUM_Y, FUENTE_NUM_B, NULL),
    [S_UNI_KCAL]  = TEXTO(TARJ2_X + TARJ_W - NUM_DER - 72u, NUM_Y + 70u, FUENTE_ETQ, "kcal"),
    [S_DIST]      = TEXTO(TARJ1_X + TARJ_W - NUM_DER - 144u, NUM_Y + 70u, FUENTE_ETQ, NULL), // "12.34 km"
    [S_AYUDA]     = TEXTO(126, 280, FUENTE_AYUDA, "PULSA PARA TERMINAR"),     // 19 x 12 px, centrado
    [S_VOLT]      = TEXTO(210, TEXTO_BARRA_Y, FUENTE_TITULO, NULL),           // depuración: "4.12V"
    [S_CORR]      = TEXTO(132, 254, FUENTE_AYUDA, NULL),                      // depuración: "CORRIENTE  -123 mA"
};

/* ---------------- Pantalla de configuración ---------------- */
enum {
    C_FONDO = 0, C_BARRA, C_TITULO, C_PASO,
    C_TARJ1, C_TARJ2, C_ETQ_PESO, C_ETQ_EST, C_PESO, C_UNI_PESO, C_EST, C_UNI_EST,
    C_SEL1, C_SEL2, C_AYUDA1, C_AYUDA2,
    C_N
};

static const elem_t elem_config[C_N] = {
    [C_FONDO]    = RECT(0, 0, LCD_ANCHO, LCD_ALTO, FUENTE_GRIS_FONDO),
    [C_BARRA]    = RECT(0, 0, LCD_ANCHO, BARRA_H, FUENTE_GRIS_BARRA),
    [C_TITULO]   = TEXTO(16, TEXTO_BARRA_Y, FUENTE_TITULO, "CONFIGURACION"),
    [C_PASO]     = TEXTO(320, TEXTO_BARRA_Y, FUENTE_TITULO, NULL),            // "PASO 1/2"
    [C_TARJ1]    = RECT(TARJ1_X, TARJ_Y, TARJ_W, TARJ_H, FUENTE_GRIS_TARJETA),
    [C_TARJ2]    = RECT(TARJ2_X, TARJ_Y, TARJ_W, TARJ_H, FUENTE_GRIS_TARJETA),
    [C_ETQ_PESO] = TEXTO(TARJ1_X + ETQ_DX, ETQ_Y, FUENTE_ETQ, "PESO"),
    [C_ETQ_EST]  = TEXTO(TARJ2_X + ETQ_DX, ETQ_Y, FUENTE_ETQ, "ESTATURA"),
    [C_PESO]     = TEXTO(NUM_X(TARJ1_X, 3u) - 42u, NUM_Y, FUENTE_NUM_A, NULL), // deja sitio a la unidad
    [C_UNI_PESO] = TEXTO(TARJ1_X + TARJ_W - NUM_DER - 36u, NUM_Y + 21u, FUENTE_ETQ, "kg"),
    [C_EST]      = TEXTO(NUM_X(TARJ2_X, 3u) - 42u, NUM_Y, FUENTE_NUM_A, NULL),
    [C_UNI_EST]  = TEXTO(TARJ2_X + TARJ_W - NUM_DER - 36u, NUM_Y + 21u, FUENTE_ETQ, "cm"),
    [C_SEL1]     = RECT(TARJ1_X, SEL_Y, TARJ_W, SEL_H, 0u),                   // gris según selección
    [C_SEL2]     = RECT(TARJ2_X, SEL_Y, TARJ_W, SEL_H, 0u),
    [C_AYUDA1]   = TEXTO(138, 264, FUENTE_AYUDA, "GIRA PARA AJUSTAR"),        // 17 x 12 px, centrado
    [C_AYUDA2]   = TEXTO(132, 290, FUENTE_AYUDA, NULL),                       // 18 x 12 px, centrado
};

/* ---------------- Aviso de batería baja ---------------- */
enum {
    A_FONDO = 0, A_BARRA, A_TITULO, A_MSG, A_DETALLE,
    A_N
};

static const elem_t elem_aviso[A_N] = {
    [A_FONDO]   = RECT(0, 0, LCD_ANCHO, LCD_ALTO, FUENTE_GRIS_FONDO),
    [A_BARRA]   = RECT(0, 0, LCD_ANCHO, BARRA_H, FUENTE_GRIS_BARRA),
    [A_TITULO]  = TEXTO(16, TEXTO_BARRA_Y, FUENTE_TITULO, "CALCAMINO"),
    [A_MSG]     = TEXTO(132, 128, FUENTE_TITULO, "BATERIA BAJA"),             // 12 x 18 px, centrado
    [A_DETALLE] = TEXTO(132, 172, FUENTE_AYUDA, "EL EQUIPO SE APAGA"),        // 18 x 12 px, centrado
};

/* ---------------- Estado ---------------- */
static pantalla_modo_t modo = PANTALLA_CONFIG;
static uint32_t sucios;            ///< Bit i = el elemento i de la pantalla visible está pendiente

static uint32_t v_pasos;
static uint32_t v_kcal;
static uint32_t v_dist;            ///< metros
static uint8_t  v_bat  = PANTALLA_BAT_DESCONOCIDA;
static uint32_t v_mv   = PANTALLA_MV_DESCONOCIDO;   // depuración
static int32_t  v_ma   = PANTALLA_MA_DESCONOCIDO;   // depuración
static uint16_t v_peso = PESO_INICIAL_KG;
static uint16_t v_est  = ESTATURA_INICIAL_CM;
static uint8_t  v_sel;             ///< 0 = peso, 1 = estatura

/* Buffers de los textos que cambian; se rellenan justo antes de dibujar y no se tocan
 * hasta que el display vuelve a LCD_LISTO (el driver los lee por DMA). */
static char txt_num[6];
static char txt_bat[5];
static char txt_volt[6];          // depuración: "4.12V"
static char txt_corr[19] = "CORRIENTE       mA"; // depuración: 18 caracteres
static char txt_dist[9];          ///< "12.34 km"
static char txt_paso[9] = "PASO 1/2";

/** Cifra '0'..'9' de v / div. */
static char cifra(uint32_t v, uint32_t div){
    return (char)('0' + (v / div) % 10u);
}

/** Escribe v en n cifras (1 a 5) con espacios a la izquierda, sin bucles. */
static const char *formato(uint32_t v, uint32_t n){
    char *d = &txt_num[5u - n];                  // alineado a la derecha dentro del buffer
    txt_num[0] = (v >= 10000u) ? cifra(v, 10000u) : ' ';
    txt_num[1] = (v >= 1000u)  ? cifra(v, 1000u)  : ' ';
    txt_num[2] = (v >= 100u)   ? cifra(v, 100u)   : ' ';
    txt_num[3] = (v >= 10u)    ? cifra(v, 10u)    : ' ';
    txt_num[4] = cifra(v, 1u);
    txt_num[5] = '\0';
    return d;
}

/** Porcentaje en 4 caracteres: " 80%", "100%" o "---%" si no se conoce. */
static const char *formato_bat(uint8_t p){
    if(p == PANTALLA_BAT_DESCONOCIDA){
        txt_bat[0] = '-'; txt_bat[1] = '-'; txt_bat[2] = '-';
    }
    else{
        txt_bat[0] = (p >= 100u) ? '1' : ' ';
        txt_bat[1] = (p >= 10u)  ? cifra(p, 10u) : ' ';
        txt_bat[2] = cifra(p, 1u);
    }
    txt_bat[3] = '%';
    txt_bat[4] = '\0';
    return txt_bat;
}

/** Distancia en km con 2 decimales, 8 caracteres: " 0.71 km", "12.34 km". */
static const char *formato_dist(uint32_t m){
    uint32_t dam = m / 10u;                      // decámetros = centésimas de km
    txt_dist[0] = (dam >= 1000u) ? cifra(dam, 1000u) : ' ';
    txt_dist[1] = cifra(dam, 100u);
    txt_dist[2] = '.';
    txt_dist[3] = cifra(dam, 10u);
    txt_dist[4] = cifra(dam, 1u);
    txt_dist[5] = ' ';
    txt_dist[6] = 'k';
    txt_dist[7] = 'm';
    txt_dist[8] = '\0';
    return txt_dist;
}

/** Solo depuración (MODO_DEPURACION): tensión en 5 caracteres, "4.12V", o "-.--V" si no hay medición. */
static const char *formato_volt(uint32_t mv){
    if(mv == PANTALLA_MV_DESCONOCIDO){
        txt_volt[0] = '-'; txt_volt[2] = '-'; txt_volt[3] = '-';
    }
    else{
        if(mv > 9999u){
            mv = 9999u;
        }
        txt_volt[0] = cifra(mv, 1000u);
        txt_volt[2] = cifra(mv, 100u);
        txt_volt[3] = cifra(mv, 10u);
    }
    txt_volt[1] = '.';
    txt_volt[4] = 'V';
    txt_volt[5] = '\0';
    return txt_volt;
}

/** Solo depuración (MODO_DEPURACION): "CORRIENTE  -123 mA" (signo y hasta 4 cifras), o "CORRIENTE  ---- mA". */
static const char *formato_corr(int32_t ma){
    if(ma == PANTALLA_MA_DESCONOCIDO){
        txt_corr[10] = ' '; txt_corr[11] = '-'; txt_corr[12] = '-'; txt_corr[13] = '-'; txt_corr[14] = '-';
        return txt_corr;
    }
    char signo = (ma < 0) ? '-' : ' ';
    uint32_t v = (ma < 0) ? (uint32_t)(-ma) : (uint32_t)ma;
    if(v > 9999u){
        v = 9999u;
    }
    txt_corr[11] = (v >= 1000u) ? cifra(v, 1000u) : ' ';
    txt_corr[12] = (v >= 100u)  ? cifra(v, 100u)  : ' ';
    txt_corr[13] = (v >= 10u)   ? cifra(v, 10u)   : ' ';
    txt_corr[14] = cifra(v, 1u);
    txt_corr[10] = ' ';
    if(v >= 1000u){
        txt_corr[10] = signo;                    // el signo va pegado a la primera cifra
    }
    else if(v >= 100u){
        txt_corr[11] = signo;
    }
    else if(v >= 10u){
        txt_corr[12] = signo;
    }
    else{
        txt_corr[13] = signo;
    }
    return txt_corr;
}

/** Máscara con todos los elementos de la pantalla indicada. */
static uint32_t todos(pantalla_modo_t m){
    switch(m){
        case PANTALLA_SESION:
#if MODO_DEPURACION
            return (1u << S_N) - 1u;
#else
            return ((1u << S_N) - 1u) & ~((1u << S_VOLT) | (1u << S_CORR));    // voltaje y corriente son solo de depuración
#endif
        case PANTALLA_BATERIA_BAJA: return (1u << A_N) - 1u;
        default:                    return (1u << C_N) - 1u;
    }
}

/** Lista de elementos de la pantalla indicada. */
static const elem_t *tabla_de(pantalla_modo_t m){
    switch(m){
        case PANTALLA_SESION:       return elem_sesion;
        case PANTALLA_BATERIA_BAJA: return elem_aviso;
        default:                    return elem_config;
    }
}

/** Texto que hay que dibujar para el elemento i de la pantalla visible. */
static const char *texto_de(uint32_t i, const elem_t *e){
    if(modo == PANTALLA_BATERIA_BAJA){
        return e->txt;
    }
    if(modo == PANTALLA_SESION){
        switch(i){
            case S_PASOS: return formato(v_pasos, 5u);
            case S_KCAL:  return formato(v_kcal, 4u);
            case S_BAT:   return formato_bat(v_bat);
            case S_DIST:  return formato_dist(v_dist);
            case S_VOLT:  return formato_volt(v_mv);   // depuración
            case S_CORR:  return formato_corr(v_ma);   // depuración
            default:      return e->txt;
        }
    }
    switch(i){
        case C_PESO: return formato(v_peso, 3u);
        case C_EST:  return formato(v_est, 3u);
        case C_PASO:
            txt_paso[5] = (char)('1' + v_sel);
            return txt_paso;
        case C_AYUDA2:
            return (v_sel == 0u) ? "PULSA PARA SEGUIR " : "PULSA PARA INICIAR";   // mismo largo
        default:
            return e->txt;
    }
}

/* ---------------- API ---------------- */
void pantalla_iniciar(void){
    modo    = PANTALLA_CONFIG;
    sucios  = todos(modo);
    v_pasos = 0;
    v_kcal  = 0;
    v_dist  = 0;
    v_bat   = PANTALLA_BAT_DESCONOCIDA;
    v_peso  = PESO_INICIAL_KG;
    v_est   = ESTATURA_INICIAL_CM;
    v_sel   = 0;
}

void pantalla_modo(pantalla_modo_t nuevo){
    if(nuevo == modo){
        return;
    }
    modo   = nuevo;
    sucios = todos(modo);                        // se redibuja la pantalla completa
}

void pantalla_config(uint16_t peso_kg, uint16_t estatura_cm, uint8_t sel){
    if(peso_kg > 999u){
        peso_kg = 999u;
    }
    if(estatura_cm > 999u){
        estatura_cm = 999u;
    }
    sel = (sel != 0u) ? 1u : 0u;

    uint32_t m = 0;
    if(peso_kg != v_peso){
        v_peso = peso_kg;
        m |= 1u << C_PESO;
    }
    if(estatura_cm != v_est){
        v_est = estatura_cm;
        m |= 1u << C_EST;
    }
    if(sel != v_sel){
        v_sel = sel;
        m |= (1u << C_SEL1) | (1u << C_SEL2) | (1u << C_PASO) | (1u << C_AYUDA2);
    }
    if(modo == PANTALLA_CONFIG){
        sucios |= m;                             // los índices solo valen en la pantalla visible
    }
}

void pantalla_actualizar(uint32_t pasos, uint32_t distancia_m, uint32_t kcal, uint8_t bateria_pct){
    if(distancia_m > 99999u) distancia_m = 99999u;   // 99.99 km
    if(pasos > 99999u){
        pasos = 99999u;
    }
    if(kcal > 9999u){
        kcal = 9999u;
    }
    if(bateria_pct != PANTALLA_BAT_DESCONOCIDA && bateria_pct > 100u){
        bateria_pct = 100u;
    }

    uint32_t m = 0;
    if(pasos != v_pasos){
        v_pasos = pasos;
        m |= 1u << S_PASOS;
    }
    if(distancia_m / 10u != v_dist / 10u){       // solo cuando cambia lo que se ve
        m |= 1u << S_DIST;
    }
    v_dist = distancia_m;
    if(kcal != v_kcal){
        v_kcal = kcal;
        m |= 1u << S_KCAL;
    }
    if(bateria_pct != v_bat){
        v_bat = bateria_pct;
        m |= 1u << S_BAT;
    }
    if(modo == PANTALLA_SESION){
        sucios |= m;
    }
}

void pantalla_voltaje(uint32_t mv){
    bool cambio = (mv == PANTALLA_MV_DESCONOCIDO || v_mv == PANTALLA_MV_DESCONOCIDO) ? (mv != v_mv) : (mv / 10u != v_mv / 10u);
    v_mv = mv;
    if(cambio && modo == PANTALLA_SESION){
        sucios |= 1u << S_VOLT;                  // solo si cambió lo que se ve (centésimas de voltio)
    }
}

void pantalla_corriente(int32_t ma){
    if(ma != v_ma){
        v_ma = ma;
        if(modo == PANTALLA_SESION){
            sucios |= 1u << S_CORR;
        }
    }
}

void pantalla_paso(void){
    if(sucios == 0u || ili9488_estado() != LCD_LISTO){
        return;                                  // nada pendiente, o el display sigue ocupado
    }

    uint32_t i = (uint32_t)__builtin_ctz(sucios);           // el pendiente de menor índice
    const elem_t *e = &tabla_de(modo)[i];
    bool lanzado;

    if(e->f == NULL){
        uint8_t g = e->gris;
        if(modo == PANTALLA_CONFIG && (i == C_SEL1 || i == C_SEL2)){
            g = (i == (uint32_t)C_SEL1 + v_sel) ? GRIS_SELECCION : FUENTE_GRIS_TARJETA;
        }
        lanzado = ili9488_rellenar_gris(e->x, e->y, e->w, e->h, g);
    }
    else{
        lanzado = ili9488_texto(e->x, e->y, e->f, texto_de(i, e));
    }

    if(lanzado){
        sucios &= ~(1u << i);
    }
}
