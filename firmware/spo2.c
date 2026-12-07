/**
 * \file    spo2.c
 * \brief   Cálculo de SpO2 por razón de razones.
 */
#include <math.h>
#include "spo2.h"
#include "config.h"

typedef struct {
    float dc;        ///< Componente continua (filtro lento)
    float ac;        ///< Componente alterna suavizada
    float energia;   ///< Suma de ac^2 en la ventana
} canal_t;

static canal_t  rj, infra;
static bool     dedo;
static uint16_t asentado;            ///< Muestras desde que se apoyó el dedo
static uint16_t en_ventana;          ///< Muestras acumuladas en la ventana actual
static float    suave;               ///< SpO2 suavizada
static uint8_t  porcentaje;
static float    r_ult, pi_ult;

void spo2_iniciar(void){
    dedo = false;
    porcentaje = 0;
    suave = 0.0f;
    r_ult = 0.0f;
    pi_ult = 0.0f;
}

static void canal_arrancar(canal_t *c, float x){
    c->dc = x;
    c->ac = 0.0f;
    c->energia = 0.0f;
}

static void canal_muestra(canal_t *c, float x){
    c->dc += SPO2_DC_ALFA * (x - c->dc);
    c->ac += SPO2_AC_ALFA * ((x - c->dc) - c->ac);
}

static void ventana_cerrar(void){
    float e_ir = infra.energia;
    float e_rj = rj.energia;
    en_ventana = 0;
    infra.energia = 0.0f;
    rj.energia = 0.0f;
    if((infra.dc <= 0.0f) || (rj.dc <= 0.0f) || (e_ir <= 0.0f)){
        return;
    }
    pi_ult = sqrtf(e_ir / (float)SPO2_VENTANA) / infra.dc;
    if(pi_ult < SPO2_PI_MIN){
        return;                      // señal demasiado débil: el ruido dominaría la razón
    }
    float r = sqrtf(e_rj / e_ir) * (infra.dc / rj.dc);
    if((r < SPO2_R_MIN) || (r > SPO2_R_MAX)){
        return;                      // fuera de lo fisiológico: movimiento o mala posición
    }
    r_ult = r;
    float v = SPO2_A - SPO2_B * r;
    v = (v > 100.0f) ? 100.0f : ((v < 70.0f) ? 70.0f : v);
    suave = (suave == 0.0f) ? v : (suave + (v - suave) * SPO2_SUAVIZADO);
    porcentaje = (uint8_t)(suave + 0.5f);
}

void spo2_muestra(uint32_t rojo, uint32_t ir){
    if((ir < MAX_IR_DEDO) || (rojo < SPO2_ROJO_DEDO)){
        dedo = false;
        porcentaje = 0;
        suave = 0.0f;
        r_ult = 0.0f;
        return;
    }
    if(!dedo){
        dedo = true;
        asentado = 0;
        en_ventana = 0;
        canal_arrancar(&rj, (float)rojo);
        canal_arrancar(&infra, (float)ir);
    }
    canal_muestra(&rj, (float)rojo);
    canal_muestra(&infra, (float)ir);
    if(asentado < SPO2_ASENTAR){
        asentado++;
        return;
    }
    rj.energia += rj.ac * rj.ac;
    infra.energia += infra.ac * infra.ac;
    en_ventana++;
    if(en_ventana >= SPO2_VENTANA){
        ventana_cerrar();
    }
}

uint8_t spo2_porcentaje(void){ return porcentaje; }
float   spo2_razon(void)     { return r_ult; }
float   spo2_perfusion(void) { return pi_ult; }
