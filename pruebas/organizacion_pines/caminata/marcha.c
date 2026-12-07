/**
 * \file    marcha.c
 * \brief   Implementación del reconocimiento de la marcha.
 */
#include "marcha.h"
#include "config.h"

static bool     caminando;
static uint8_t  candidatos;      ///< Pasos seguidos que todavía no confirman una marcha
static uint32_t ult_paso_ms;     ///< Último paso visto (de marcha o candidato)
static uint32_t fin_ms;          ///< Último paso de una marcha reconocida
static uint32_t total;           ///< Pasos de marchas reconocidas

void marcha_init(uint32_t ahora_ms){
    caminando   = false;
    candidatos  = 0;
    ult_paso_ms = ahora_ms;
    fin_ms      = ahora_ms;
    total       = 0;
}

void marcha_paso(uint32_t t_ms){
    if((t_ms - ult_paso_ms) > MARCHA_INTERVALO_MAX_MS){
        caminando  = false;                      // hubo una pausa: lo anterior ya no cuenta como seguido
        candidatos = 0;
    }
    ult_paso_ms = t_ms;

    if(caminando){
        total++;
        fin_ms = t_ms;
        return;
    }
    candidatos++;
    if(candidatos >= MARCHA_PASOS_CONFIRMA){
        caminando  = true;                       // se confirma la marcha con todos sus pasos
        total     += candidatos;
        candidatos = 0;
        fin_ms     = t_ms;
    }
}

void marcha_actualizar(uint32_t ahora_ms){
    if((ahora_ms - ult_paso_ms) > MARCHA_INTERVALO_MAX_MS){
        caminando  = false;                      // la marcha terminó en ult_paso_ms
        candidatos = 0;                          // y los pasos sueltos se descartan
    }
}

bool marcha_caminando(void){
    return caminando;
}

uint32_t marcha_total(void){
    return total;
}

uint32_t marcha_fin_ms(void){
    return fin_ms;
}
