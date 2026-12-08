/**
 * \file    movimiento.c
 * \brief   Estado de actividad del brazo.
 */
#include <math.h>
#include "movimiento.h"
#include "config.h"
#include "caminata/pasos.h"
#include "caminata/marcha.h"
#include "drivers/bmi160.h"
#include "drivers/giro.h"

static mov_estado_t estado = MOV_QUIETO;
static uint8_t      espera;          ///< Segundos que faltan para dar por terminado el movimiento fuerte
static bool         aviso;           ///< Empezó un movimiento fuerte y aún no se ha avisado

/** Aceleración dinámica en g: cuánto se aleja la magnitud de 1 g. 0 si la IMU no está lista. */
static float acel_dinamica_g(void){
    if(imu_estado() != IMU_LISTA){
        return 0.0f;
    }
    float g = sqrtf((float)pasos_magnitud() / 8192.0f);          // 8192 equivale a 1 g al cuadrado
    return fabsf(g - 1.0f);
}

/** Si esta lectura es un movimiento fuerte del brazo. Al caminar el brazo se balancea: se exige más. */
static bool lectura_brusca(bool caminando){
    float dps = giro_valido() ? giro_dps() : 0.0f;
    if(caminando){
        return dps >= MOV_GIRO_CAMINA_DPS;
    }
    return (dps >= MOV_GIRO_DPS) || (acel_dinamica_g() >= MOV_ACEL_DIN_G);
}

void movimiento_segundo(void){
    bool caminando = marcha_caminando();
    bool antes_brazo = (estado == MOV_BRAZO);
    if(lectura_brusca(caminando)){
        espera = MOV_ESPERA_S;
    }
    else if(espera > 0u){
        espera--;
    }
    if(espera > 0u){
        estado = MOV_BRAZO;
        if(!antes_brazo){
            aviso = true;
        }
    }
    else{
        estado = caminando ? MOV_CAMINANDO : MOV_QUIETO;
    }
}

mov_estado_t movimiento_estado(void){
    return estado;
}

bool movimiento_confiable(void){
    return estado != MOV_BRAZO;
}

bool movimiento_nuevo_brusco(void){
    bool r = aviso;
    aviso = false;
    return r;
}
