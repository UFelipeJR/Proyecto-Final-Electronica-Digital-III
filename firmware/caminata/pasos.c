/**
 * \file    pasos.c
 * \brief   Implementación del detector de pasos.
 */
#include "pasos.h"
#include "config.h"
#include "eventos.h"
#include "drivers/bmi160.h"
#include "pico/time.h"
#if PASOS_DEBUG
#include <stdio.h>
#endif

#define GRAVEDAD_REF   8192      ///< Valor de la magnitud `s` en reposo (1 g)

typedef enum {
    DET_ARMADO,     ///< Listo: el próximo pico por encima del umbral cuenta
    DET_ALTO        ///< Ya contó: espera a que la señal baje para armarse
} estado_det_t;

static imu_lote_t   lote;            ///< Lote que se está procesando
static uint8_t      idx;             ///< Muestra del lote que toca procesar
static uint8_t      pend;            ///< Muestras que faltan en el lote (0 = no hay lote)

static int32_t      filtrada;        ///< Magnitud suavizada
static int32_t      base;            ///< Nivel medio (la gravedad)
static int32_t      senal;           ///< filtrada - base: lo que se compara con el umbral
static estado_det_t estado_det;

static uint32_t     n_muestra;       ///< Muestras procesadas (sirve para el tiempo mínimo entre pasos)
static uint32_t     ult_n;           ///< Número de muestra del último paso
static uint32_t     total;           ///< Pasos contados
static uint32_t     ult_ms;          ///< Instante del último paso
static int32_t      ult_s;           ///< Última magnitud al cuadrado (8192 = 1 g al cuadrado)

void pasos_init(void){
    idx = 0;
    pend = 0;
    filtrada = GRAVEDAD_REF;
    base = GRAVEDAD_REF;
    senal = 0;
    estado_det = DET_ARMADO;
    n_muestra = PASOS_REFRACTARIO;
    ult_n = 0;
    total = 0;
    ult_ms = 0;
}

bool pasos_procesar(void){
    bool paso = false;

    /* Si no hay lote en curso, intenta tomar el siguiente de la cola */
    if(pend == 0){
        if(!imu_lote_leer(&lote)){
            return false;                       // no hay datos
        }
        idx = 0;
        pend = IMU_FRAMES_WM;
    }

    /* 1) Magnitud al cuadrado, en enteros (el >> 13 deja 1 g en 8192) */
    const imu_muestra_t *m = &lote.m[idx];
    int32_t x = m->x;
    int32_t y = m->y;
    int32_t z = m->z;
    int32_t s = (int32_t)(((uint32_t)(x * x) + (uint32_t)(y * y) + (uint32_t)(z * z)) >> 13);

    ult_s = s;

    /* 2) y 3) Suavizar y quitar la gravedad */
    filtrada += (s - filtrada) >> PASOS_FILTRO_SHIFT;
    base     += (s - base)     >> PASOS_BASE_SHIFT;
    senal = filtrada - base;
    n_muestra++;

    /* 4) Detector con histéresis y tiempo mínimo entre pasos */
    switch(estado_det){
    case DET_ARMADO:
        if((senal > PASOS_UMBRAL_SUBIDA) && ((n_muestra - ult_n) >= PASOS_REFRACTARIO)){
            total++;
            ult_n = n_muestra;
            ult_ms = to_ms_since_boot(get_absolute_time());
            estado_det = DET_ALTO;
            paso = true;
        }
        break;
    case DET_ALTO:
        if(senal < PASOS_UMBRAL_BAJADA){
            estado_det = DET_ARMADO;
        }
        break;
    }

#if PASOS_DEBUG
    printf("x=%d y=%d z=%d d=%ld\n", (int)x, (int)y, (int)z, (long)senal);
#endif

    /* Avanza: si quedan muestras vuelve por ellas; si no, revisa si hay otro lote */
    idx++;
    pend--;
    if(pend != 0){
        eventos_publicar(EV_PASOS);
    }
    else{
        eventos_publicar(EV_IMU_LOTE);          // si no había más, la próxima llamada no hace nada
    }
    return paso;
}

int32_t pasos_magnitud(void){
    return ult_s;
}

uint32_t pasos_total(void){
    return total;
}

uint32_t pasos_ultimo_ms(void){
    return ult_ms;
}