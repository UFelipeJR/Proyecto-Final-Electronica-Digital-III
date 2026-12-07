/**
 * \file    sesion.c
 * \brief   Implementación de la sesión de caminata.
 */
#include "sesion.h"
#include "config.h"
#include "caminata/marcha.h"
#include <stdint.h>

static sesion_estado_t estado   = SESION_CFG_PESO;
static uint16_t        peso     = PESO_INICIAL_KG;
static uint16_t        estatura = ESTATURA_INICIAL_CM;
static uint32_t        pasos_base;     ///< Pasos del detector cuando empezó la sesión

/** Suma paso a v y lo deja dentro de [min, max]. */
static uint16_t ajustar(uint16_t v, int8_t paso, uint16_t min, uint16_t max){
    int32_t n = (int32_t)v + paso;
    if(n < (int32_t)min){
        n = (int32_t)min;
    }
    if(n > (int32_t)max){
        n = (int32_t)max;
    }
    return (uint16_t)n;
}

void sesion_init(void){
    estado     = SESION_CFG_PESO;
    peso       = PESO_INICIAL_KG;
    estatura   = ESTATURA_INICIAL_CM;
    pasos_base = 0;
}

void sesion_giro(int8_t paso){
    if(estado == SESION_CFG_PESO){
        peso = ajustar(peso, paso, PESO_MIN_KG, PESO_MAX_KG);
    }
    else if(estado == SESION_CFG_ESTATURA){
        estatura = ajustar(estatura, paso, ESTATURA_MIN_CM, ESTATURA_MAX_CM);
    }
    /* en ACTIVA girar no cambia nada */
}

void sesion_boton(void){
    if(estado == SESION_CFG_PESO){
        estado = SESION_CFG_ESTATURA;
    }
    else if(estado == SESION_CFG_ESTATURA){
        pasos_base = marcha_total();              // la sesión nueva empieza con los acumulados en cero
        estado = SESION_ACTIVA;
    }
    else{
        estado = SESION_CFG_PESO;                // vuelve a configuración conservando los valores
    }
}

sesion_estado_t sesion_estado(void){
    return estado;
}

uint16_t sesion_peso(void){
    return peso;
}

uint16_t sesion_estatura(void){
    return estatura;
}

uint32_t sesion_pasos(void){
    if(estado != SESION_ACTIVA){
        return 0;
    }
    return marcha_total() - pasos_base;
}

uint32_t sesion_distancia_m(void){
    /* pasos * estatura[cm] * 415 / 1000 = cm recorridos; / 100 = metros */
    uint64_t cm_x1000 = (uint64_t)sesion_pasos() * estatura * PASO_X1000_ESTATURA;
    return (uint32_t)(cm_x1000 / 100000ull);
}

/**
 * Gasto calórico neto de la caminata, en kcal enteras.
 *
 * Modelo:
 *  - Distancia: pasos x longitud de paso, con longitud = 0.415 x estatura.
 *  - Ecuación metabólica del ACSM para caminar en plano: VO2 = 0.1 * v + 3.5 [ml O2/kg/min],
 *    con v en m/min. El 3.5 es el consumo en reposo (metabolismo basal) y no se suma.
 *    Queda 0.1 ml O2 por kg y por metro, que con 1 L O2 = 5 kcal da 0.0005 kcal/(kg*m).
 *
 *    kcal = pasos * estatura[cm] * 0.415 / 100 * peso[kg] * 0.0005
 *         = pasos * estatura * 415 * peso * 5 / 10^9
 *
 * Todo en enteros de 64 bits: con 99999 pasos, 220 cm y 200 kg el producto es ~9e12.
 * Solo se recalcula cuando cambian los pasos.
 */
uint32_t sesion_kcal(void){
    static uint32_t pasos_previos = UINT32_MAX;
    static uint32_t kcal_previas;

    uint32_t p = sesion_pasos();
    if(p != pasos_previos){
        uint64_t num = (uint64_t)p * estatura * PASO_X1000_ESTATURA * peso * KCAL_X1E4_POR_KG_M;
        kcal_previas  = (uint32_t)(num / 1000000000ull);   // 1000 (paso) x 100 (cm->m) x 10000 (kcal)
        pasos_previos = p;
    }
    return kcal_previas;
}
