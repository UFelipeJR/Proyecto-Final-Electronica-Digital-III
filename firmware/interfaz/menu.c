/**
 * \file    menu.c
 * \brief   Menú de modos (480 x 320) sobre el motor de pantalla.
 */
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "datos.h"
#include "config.h"
#include "interfaz/figura.h"
#include "interfaz/fondo.h"

#define N_TABS    6u
#define TAB_HORA  3u
#define SUB_AJUSTE 2u        ///< Subsección AJUST de la pestaña HORA
#define TAB_CONF  4u
#define TAB_SENS  5u

/* ---------------- Contenido de cada pestaña ---------------- */
typedef enum {
    C_NINGUNO, C_PULSO, C_SPO2, C_TEMP, C_GSR, C_ACEL, C_GIRO, C_PASOS,
    C_BATERIA, C_VOLT, C_CORR, C_POT, C_HORA, C_FECHA, C_IMU, C_RTC, C_AJUSTE
} campo_t;

typedef struct {
    const char *nombre;      ///< Subsección (6 caracteres)
    const char *etiqueta;    ///< Rótulo de la caja inferior (12 caracteres)
    const char *unidad;      ///< 3 caracteres
    campo_t     campo;
    uint16_t    div;         ///< El dato crudo se divide por esto para mostrarlo
    uint8_t     dec;         ///< Decimales que se muestran
} item_t;

static const char *const TABS[N_TABS] = { "VITAL", "MOV  ", "PWR  ", "HORA ", "CONF ", "SENS " };
static const uint8_t     NSUB[N_TABS] = { 4, 3, 4, 3, 5, 1 };

static const item_t ITEMS[N_TABS][5] = {
    { { "PULSO ", "PULSO       ", "BPM", C_PULSO, 1, 0 },
      { "SPO2  ", "SPO2        ", "%  ", C_SPO2, 1, 0 },
      { "TEMP  ", "TEMP        ", "C  ", C_TEMP, 10, 1 },
      { "GSR   ", "GSR         ", "US ", C_GSR, 10, 1 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 } },
    { { "ACEL  ", "ACEL        ", "G  ", C_ACEL, 10, 1 },
      { "GIRO  ", "GIRO        ", "DPS", C_GIRO, 1, 0 },
      { "PASOS ", "PASOS       ", "   ", C_PASOS, 1, 0 },
      { "      ", "IMU         ", "   ", C_IMU, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 } },
    { { "BATER ", "BATERIA     ", "%  ", C_BATERIA, 1, 0 },
      { "VOLT  ", "VOLTAJE     ", "V  ", C_VOLT, 1000, 2 },
      { "CORR  ", "CORRIENTE   ", "MA ", C_CORR, 1, 0 },
      { "POT   ", "POTENCIA    ", "MW ", C_POT, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 } },
    { { "HORA  ", "HORA        ", "   ", C_HORA, 1, 0 },
      { "FECHA ", "FECHA       ", "   ", C_FECHA, 1, 0 },
      { "AJUST ", "AJUSTES     ", "   ", C_AJUSTE, 1, 0 },
      { "      ", "RTC         ", "   ", C_RTC, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 } },
    { { "BLE   ", "BLUETOOTH   ", "   ", C_NINGUNO, 1, 0 },
      { "BUZZ  ", "BUZZER      ", "   ", C_NINGUNO, 1, 0 },
      { "VIBRA ", "VIBRACION   ", "   ", C_NINGUNO, 1, 0 },
      { "LUZ   ", "BRILLO      ", "   ", C_NINGUNO, 1, 0 },
      { "SALIR ", "            ", "   ", C_NINGUNO, 1, 0 } },
    { { "PANEL ", "            ", "   ", C_NINGUNO, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 },
      { "      ", "            ", "   ", C_NINGUNO, 1, 0 } },
};

/* ---------------- Estado ---------------- */
static uint8_t tab;                       ///< Pestaña elegida
static uint8_t sub;                       ///< Subsección elegida
static bool    dentro;                    ///< false = navegando entre pestañas; true = dentro de una
static bool    cfg[3] = { true, true, true };   ///< 0 = Bluetooth, 1 = buzzer, 2 = vibración

/** Niveles de brillo de la luz de fondo, en porcentaje. El elegido arranca en el más alto. */
static const uint8_t BRILLOS[4] = { 25, 50, 75, 100 };
static uint8_t       brillo = 3;                 ///< Índice en BRILLOS

bool menu_ble_habilitado(void)    { return cfg[0]; }
bool menu_buzzer_habilitado(void) { return cfg[1]; }
bool menu_vibra_habilitado(void)  { return cfg[2]; }
uint8_t menu_brillo_pct(void)     { return BRILLOS[brillo]; }

/* ---------------- Datos como texto ---------------- */
static uint16_t crudo(campo_t c){
    switch(c){
    case C_PULSO:   return datos.pulso;
    case C_SPO2:    return datos.spo2;
    case C_TEMP:    return datos.temp;
    case C_GSR:     return datos.gsr;
    case C_ACEL:    return datos.acel;
    case C_GIRO:    return datos.giro;
    case C_PASOS:   return datos.pasos;
    case C_BATERIA: return datos.bateria;
    case C_VOLT:    return datos.volt;
    case C_CORR:    return datos.corr;
    case C_POT:     return datos.pot;
    default:        return DATO_ND;
    }
}

/** Escribe el valor del item (sin unidad ni relleno). Un dato que no está disponible sale como "--". */
static void valor_texto(const item_t *it, char *dst, size_t n){
    static const uint16_t P10[3] = { 1, 10, 100 };
    if(it->campo == C_HORA){
        snprintf(dst, n, "%02u:%02u", (unsigned)datos.hora, (unsigned)datos.minuto);
    }
    else if(it->campo == C_FECHA){
        snprintf(dst, n, "%02u/%02u", (unsigned)datos.dia, (unsigned)datos.mes);
    }
    else if(it->campo == C_IMU){
        snprintf(dst, n, "%s", datos.imu_ok ? "OK" : "N/D");
    }
    else if(it->campo == C_AJUSTE){
        snprintf(dst, n, "PULSA");
    }
    else if(it->campo == C_RTC){
        snprintf(dst, n, "%s", datos.rtc_ok ? "OK" : "N/D");
    }
    else if(crudo(it->campo) == DATO_ND){
        snprintf(dst, n, "--");
    }
    else if(it->dec == 0){
        snprintf(dst, n, "%u", (unsigned)(crudo(it->campo) / it->div));
    }
    else{
        uint16_t v = crudo(it->campo);
        unsigned frac = (unsigned)((v % it->div) * P10[it->dec] / it->div);
        snprintf(dst, n, "%u.%0*u", (unsigned)(v / it->div), (int)it->dec, frac);
    }
}

/** Texto de una casilla de CONF: ON/OFF en los interruptores, el porcentaje en el brillo y nada en SALIR. */
static void texto_conf(uint8_t k, char *dst, size_t n){
    if(k < 3){
        snprintf(dst, n, "%s", cfg[k] ? "ON" : "OFF");
    }
    else if(k == 3){
        snprintf(dst, n, "%u%%", (unsigned)BRILLOS[brillo]);
    }
    else{
        dst[0] = '\0';
    }
}

/** Rótulo, valor y unidad de un item, ya rellenos al ancho de su campo (6, 5 y 3). */
static void textos_lado(uint8_t t, uint8_t k, char *rot, char *val, char *uni){
    const item_t *it = &ITEMS[t][k];
    char v[12];
    snprintf(rot, 8, "%-6.6s", it->nombre);
    if(t == TAB_CONF){
        texto_conf(k, v, sizeof v);
        snprintf(val, 8, "%-5.5s", v);
        snprintf(uni, 8, "   ");
    }
    else if(t == TAB_SENS){
        snprintf(val, 8, "SENS ");
        snprintf(uni, 8, "   ");
    }
    else{
        valor_texto(it, v, sizeof v);
        snprintf(val, 8, "%-5.5s", v);
        snprintf(uni, 8, "%-3.3s", it->unidad);
    }
}

/** Valor de la caja inferior k de la pestaña t: "valor unidad" a 6 caracteres. */
static void texto_caja(uint8_t t, uint8_t k, char *dst){
    const item_t *it = &ITEMS[t][k];
    char v[12], u[20];
    if(t == TAB_SENS){
        snprintf(dst, 8, "%-6s", "");
    }
    else if(t == TAB_CONF){
        texto_conf(k, v, sizeof v);
        snprintf(dst, 8, "%-6.6s", v);
    }
    else{
        valor_texto(it, v, sizeof v);
        snprintf(u, sizeof u, "%s %s", v, it->unidad);
        snprintf(dst, 8, "%-6.6s", u);
    }
}

/* ---------------- Elementos (el número es el orden de dibujo) ---------------- */
typedef enum {
    M_FONDO, M_LINEA,
    M_TAB0, M_TAB1, M_TAB2, M_TAB3, M_TAB4, M_TAB5,
    M_SUB0, M_SUB1, M_SUB2, M_SUB3, M_SUB4,
    M_FIG,
    M_LI_ROT, M_LI_VAL, M_LI_UNI, M_LD_ROT, M_LD_VAL, M_LD_UNI,
    M_CAJA0, M_CAJA1, M_CAJA2, M_CAJA3, M_CAJA4,
    M_CL0, M_CL1, M_CL2, M_CL3, M_CL4,
    M_CV0, M_CV1, M_CV2, M_CV3, M_CV4,
    M_BAT_CAJA, M_BAT_TXT, M_NIVEL_CAJA, M_NIVEL_LLENA, M_NIVEL_VACIA, M_HORA_CAJA, M_HORA_TXT,
    M_CURSOR,
    N_M
} id_menu_t;

#define NIVEL_X  166u    ///< Barra de nivel de la franja inferior
#define NIVEL_Y  270u
#define NIVEL_W  148u
#define NIVEL_H  16u

static char b_tab[N_TABS][8], b_sub[5][10];
static char b_rot_i[8], b_val_i[8], b_uni_i[8], b_rot_d[8], b_val_d[8], b_uni_d[8];
static char b_cl[5][14], b_cv[5][10], b_bat[12], b_hora[8], b_cursor[4];

#define RECT(x_, y_, w_, h_, c_)   { .tipo = EL_RECT,  .x = (x_), .y = (y_), .w = (w_), .h = (h_), .color = (c_) }
#define TEXTO(x_, y_, f_, t_)      { .tipo = EL_TEXTO, .x = (x_), .y = (y_), .fuente = &(f_), .texto = (t_) }
#define IMAGEN(x_, y_, w_, h_, i_) { .tipo = EL_IMG,   .x = (x_), .y = (y_), .w = (w_), .h = (h_), .img = (i_) }

#define TAB_X(i)    (20 + 72 * (i))      // 6 pestañas de 6 caracteres (72 px)
#define SUB_X(k)    (24 + 86 * (k))      // 5 subsecciones de 7 caracteres (84 px)
#define CAJA_X(k)   (24 + 86 * (k))      // 5 cajas de 82 px, una por dato
#define IZQ_X       36                   // columna de datos izquierda
#define DER_X       300                  // columna de datos derecha

static elemento_t el[N_M] = {
    [M_FONDO]       = IMAGEN(0, 0, LCD_ANCHO, LCD_ALTO, fondo_px),
    [M_LINEA]       = RECT(24, 42, 432, 2, COL_MED),
    [M_TAB0]        = TEXTO(TAB_X(0), 20, FUENTE_M_MED_NEG, b_tab[0]),
    [M_TAB1]        = TEXTO(TAB_X(1), 20, FUENTE_M_MED_NEG, b_tab[1]),
    [M_TAB2]        = TEXTO(TAB_X(2), 20, FUENTE_M_MED_NEG, b_tab[2]),
    [M_TAB3]        = TEXTO(TAB_X(3), 20, FUENTE_M_MED_NEG, b_tab[3]),
    [M_TAB4]        = TEXTO(TAB_X(4), 20, FUENTE_M_MED_NEG, b_tab[4]),
    [M_TAB5]        = TEXTO(TAB_X(5), 20, FUENTE_M_MED_NEG, b_tab[5]),
    [M_SUB0]        = TEXTO(SUB_X(0), 50, FUENTE_M_OSC_GLO, b_sub[0]),
    [M_SUB1]        = TEXTO(SUB_X(1), 50, FUENTE_M_OSC_GLO, b_sub[1]),
    [M_SUB2]        = TEXTO(SUB_X(2), 50, FUENTE_M_OSC_GLO, b_sub[2]),
    [M_SUB3]        = TEXTO(SUB_X(3), 50, FUENTE_M_OSC_GLO, b_sub[3]),
    [M_SUB4]        = TEXTO(SUB_X(4), 50, FUENTE_M_OSC_GLO, b_sub[4]),
    [M_FIG]         = IMAGEN((LCD_ANCHO - FIGURA_CHICA_ANCHO) / 2, 72, FIGURA_CHICA_ANCHO, FIGURA_CHICA_ALTO, figura_chica_px),
    [M_LI_ROT]      = TEXTO(IZQ_X, 92, FUENTE_M_MED_GLO, b_rot_i),
    [M_LI_VAL]      = TEXTO(IZQ_X, 116, FUENTE_G_BRI_GLO, b_val_i),
    [M_LI_UNI]      = TEXTO(IZQ_X, 146, FUENTE_M_MED_GLO, b_uni_i),
    [M_LD_ROT]      = TEXTO(DER_X, 92, FUENTE_M_MED_GLO, b_rot_d),
    [M_LD_VAL]      = TEXTO(DER_X, 116, FUENTE_G_BRI_GLO, b_val_d),
    [M_LD_UNI]      = TEXTO(DER_X, 146, FUENTE_M_MED_GLO, b_uni_d),
    [M_CAJA0]       = RECT(CAJA_X(0), 220, 82, 32, COL_CAJ),
    [M_CAJA1]       = RECT(CAJA_X(1), 220, 82, 32, COL_CAJ),
    [M_CAJA2]       = RECT(CAJA_X(2), 220, 82, 32, COL_CAJ),
    [M_CAJA3]       = RECT(CAJA_X(3), 220, 82, 32, COL_CAJ),
    [M_CAJA4]       = RECT(CAJA_X(4), 220, 82, 32, COL_CAJ),
    [M_CL0]         = TEXTO(CAJA_X(0) + 5, 222, FUENTE_P_MED_CAJ, b_cl[0]),
    [M_CL1]         = TEXTO(CAJA_X(1) + 5, 222, FUENTE_P_MED_CAJ, b_cl[1]),
    [M_CL2]         = TEXTO(CAJA_X(2) + 5, 222, FUENTE_P_MED_CAJ, b_cl[2]),
    [M_CL3]         = TEXTO(CAJA_X(3) + 5, 222, FUENTE_P_MED_CAJ, b_cl[3]),
    [M_CL4]         = TEXTO(CAJA_X(4) + 5, 222, FUENTE_P_MED_CAJ, b_cl[4]),
    [M_CV0]         = TEXTO(CAJA_X(0) + 5, 234, FUENTE_M_BRI_CAJ, b_cv[0]),
    [M_CV1]         = TEXTO(CAJA_X(1) + 5, 234, FUENTE_M_BRI_CAJ, b_cv[1]),
    [M_CV2]         = TEXTO(CAJA_X(2) + 5, 234, FUENTE_M_BRI_CAJ, b_cv[2]),
    [M_CV3]         = TEXTO(CAJA_X(3) + 5, 234, FUENTE_M_BRI_CAJ, b_cv[3]),
    [M_CV4]         = TEXTO(CAJA_X(4) + 5, 234, FUENTE_M_BRI_CAJ, b_cv[4]),
    [M_BAT_CAJA]    = RECT(24, 262, 130, 32, COL_CAJ),
    [M_BAT_TXT]     = TEXTO(34, 270, FUENTE_M_BRI_CAJ, b_bat),
    [M_NIVEL_CAJA]  = RECT(160, 262, 160, 32, COL_CAJ),
    [M_NIVEL_LLENA] = RECT(NIVEL_X, NIVEL_Y, 0, NIVEL_H, COL_BRI),
    [M_NIVEL_VACIA] = RECT(NIVEL_X, NIVEL_Y, NIVEL_W, NIVEL_H, COL_NEG),
    [M_HORA_CAJA]   = RECT(326, 262, 130, 32, COL_CAJ),
    [M_HORA_TXT]    = TEXTO(361, 270, FUENTE_M_BRI_CAJ, b_hora),
    [M_CURSOR]      = TEXTO(466, 20, FUENTE_M_BRI_NEG, b_cursor),
};

const pantalla_t pantalla_menu = { el, N_M };

/* ---------------- Actualización de lo que se muestra ---------------- */
/** Si el texto nuevo es distinto del que hay, lo guarda y marca el elemento para redibujar. */
static void poner(uint8_t id, char *buf, const char *nuevo){
    if(strcmp(buf, nuevo) != 0){
        strcpy(buf, nuevo);
        pantalla_marcar(&pantalla_menu, id);
    }
}

/** Cambia la fuente de un texto y lo marca si era otra. */
static void poner_fuente(uint8_t id, const fuente_t *f){
    if(el[id].fuente != f){
        el[id].fuente = f;
        pantalla_marcar(&pantalla_menu, id);
    }
}

/** Pestaña i: apagada, activa navegando (brillo) o activa por dentro (medio); la activa lleva una flecha. */
static void poner_tab(uint8_t i){
    bool activa = (i == tab);
    char t[10];
    snprintf(t, sizeof t, "%c%s", activa ? '>' : ' ', TABS[i]);
    poner(M_TAB0 + i, b_tab[i], t);
    poner_fuente(M_TAB0 + i, (activa && !dentro) ? &FUENTE_M_BRI_NEG : &FUENTE_M_MED_NEG);
}

/** Subsección k: apagada (oscura), elegida sin entrar (media) o elegida por dentro (brillo, con corchetes). */
static void poner_sub(uint8_t k){
    bool existe = (k < NSUB[tab]);
    bool activa = existe && (k == sub);
    bool resalta = activa && dentro;
    char t[12];
    snprintf(t, sizeof t, "%c%-5.5s%c", resalta ? '[' : ' ', existe ? ITEMS[tab][k].nombre : "", resalta ? ']' : ' ');
    poner(M_SUB0 + k, b_sub[k], t);
    poner_fuente(M_SUB0 + k, resalta ? &FUENTE_M_BRI_GLO : (activa ? &FUENTE_M_MED_GLO : &FUENTE_M_OSC_GLO));
}

/** Caja inferior k: rótulo y valor. */
static void poner_caja(uint8_t k){
    char t[16];
    snprintf(t, sizeof t, "%-12.12s", ITEMS[tab][k].etiqueta);
    poner(M_CL0 + k, b_cl[k], t);
    texto_caja(tab, k, t);
    poner(M_CV0 + k, b_cv[k], t);
}

/** Datos de los lados: a la izquierda la subsección elegida; a la derecha, la siguiente (o la ayuda en CONF). */
static void poner_lados(void){
    char r[8], v[8], u[8];
    textos_lado(tab, sub, r, v, u);
    poner(M_LI_ROT, b_rot_i, r);
    poner(M_LI_VAL, b_val_i, v);
    poner(M_LI_UNI, b_uni_i, u);
    if((tab == TAB_CONF) || (tab == TAB_SENS)){
        poner(M_LD_ROT, b_rot_d, "ACCION");
        poner(M_LD_VAL, b_val_d, "PULSA");
        poner(M_LD_UNI, b_uni_d, "   ");
    }
    else{
        textos_lado(tab, (uint8_t)((sub + 1u) % NSUB[tab]), r, v, u);
        poner(M_LD_ROT, b_rot_d, r);
        poner(M_LD_VAL, b_val_d, v);
        poner(M_LD_UNI, b_uni_d, u);
    }
}

/** Franja inferior: batería, barra de nivel y hora. */
static void poner_franja(void){
    char t[16], u[16];
    snprintf(u, sizeof u, "BAT %u%%", (unsigned)datos.bateria);
    snprintf(t, sizeof t, "%-8s", u);
    poner(M_BAT_TXT, b_bat, t);
    snprintf(t, sizeof t, "%02u:%02u", (unsigned)datos.hora, (unsigned)datos.minuto);
    poner(M_HORA_TXT, b_hora, t);

    uint16_t lleno = (uint16_t)((datos.bateria > 100u ? 100u : datos.bateria) * NIVEL_W / 100u);
    if(el[M_NIVEL_LLENA].w != lleno){
        el[M_NIVEL_LLENA].w = lleno;
        el[M_NIVEL_VACIA].x = (uint16_t)(NIVEL_X + lleno);
        el[M_NIVEL_VACIA].w = (uint16_t)(NIVEL_W - lleno);
        pantalla_marcar(&pantalla_menu, M_NIVEL_LLENA);
        pantalla_marcar(&pantalla_menu, M_NIVEL_VACIA);
    }
}

void menu_refrescar(void){
    poner_tab(0); poner_tab(1); poner_tab(2); poner_tab(3); poner_tab(4); poner_tab(5);
    poner_sub(0); poner_sub(1); poner_sub(2); poner_sub(3); poner_sub(4);
    poner_lados();
    poner_caja(0); poner_caja(1); poner_caja(2); poner_caja(3); poner_caja(4);
    poner_franja();
}

void menu_cursor(bool encendido){
    poner(M_CURSOR, b_cursor, encendido ? "_" : " ");
}

/* ---------------- Navegación ---------------- */
void menu_abrir(void){
    dentro = false;
    menu_refrescar();
}

void menu_girar(int8_t paso){
    if(!dentro){
        tab = (uint8_t)((tab + N_TABS + paso) % N_TABS);
        sub = 0;
    }
    else{
        sub = (uint8_t)((sub + NSUB[tab] + paso) % NSUB[tab]);
    }
    menu_refrescar();
}

menu_res_t menu_pulsar(void){
    if(!dentro && (tab == TAB_SENS)){
        return MENU_PANEL;               // esta pestaña no tiene "dentro": abre el panel de sensores
    }
    if(!dentro){
        dentro = true;
    }
    else if(tab != TAB_CONF){
        dentro = false;
        if((tab == TAB_HORA) && (sub == SUB_AJUSTE)){
            menu_refrescar();
            return MENU_AJUSTE;          // AJUST no se queda dentro: abre la pantalla de ajuste de hora
        }
    }
    else if(sub < 3){
        cfg[sub] = !cfg[sub];            // un interruptor: se cambia y se sigue dentro
    }
    else if(sub == 3){
        brillo = (uint8_t)((brillo + 1u) % 4u);   // brillo: pasa al nivel siguiente y se sigue dentro
    }
    else{
        dentro = false;
        menu_refrescar();
        return MENU_SALIR;
    }
    menu_refrescar();
    return MENU_NADA;
}
