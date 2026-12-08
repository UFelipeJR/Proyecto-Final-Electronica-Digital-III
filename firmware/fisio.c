/**
 * \file    fisio.c
 * \brief   Implementación del procesamiento de PPG y EDA y de la detección de estrés.
 */
#include "fisio.h"
#include "config.h"
#include "modelo_estres.h"

/* ---------------- Filtro pasabanda 0.7 - 3.5 Hz a 100 sps ----------------
 * Dos pasa-altos y dos pasa-bajos Butterworth de 2.º orden (4.º orden cada lado), causales. El modelo se entrenó con
 * filtfilt (sin retardo), que aquí no se puede: el retardo no cambia el conteo de pulsos en 30 s. */
#define PPG_DISTANCIA_MIN   30u      ///< 297 ms a 64 Hz, en muestras de 100 Hz
#define BPM_MIN             40u
#define BPM_MAX             200u

typedef struct {
    float b0, b1, b2, a1, a2;        ///< Coeficientes (a0 = 1)
    float z1, z2;                    ///< Estado (forma directa II transpuesta)
} biquad_t;

static biquad_t hp1 = { 9.829770233e-01f, -1.965954047e+00f, 9.829770233e-01f, -1.965002984e+00f, 9.669051095e-01f, 0, 0 };
static biquad_t hp2 = { 9.604997712e-01f, -1.920999542e+00f, 9.604997712e-01f, -1.920070227e+00f, 9.219288578e-01f, 0, 0 };
static biquad_t lp1 = { 1.111383801e-02f, 2.222767602e-02f, 1.111383801e-02f, -1.801448920e+00f, 8.459042725e-01f, 0, 0 };
static biquad_t lp2 = { 1.002183724e-02f, 2.004367447e-02f, 1.002183724e-02f, -1.624445836e+00f, 6.645331847e-01f, 0, 0 };

static float seccion(biquad_t *f, float x){
    float y = f->b0 * x + f->z1;
    f->z1 = f->b1 * x - f->a1 * y + f->z2;
    f->z2 = f->b2 * x - f->a2 * y;
    return y;
}

static void borrar(biquad_t *f){
    f->z1 = 0.0f;
    f->z2 = 0.0f;
}

/* ---------------- Segmento de 15 s ---------------- */
typedef struct {
    uint16_t pulsos;
    uint16_t n;                      ///< Muestras de EDA acumuladas
    float    min, max, suma;
    bool     valido;                 ///< Nada falló durante el segmento
} segmento_t;

static segmento_t actual, previo;
static bool       previo_ok;
static uint8_t    segundos;

static void limpiar(segmento_t *s){
    s->pulsos = 0;
    s->n = 0;
    s->min = 0.0f;
    s->max = 0.0f;
    s->suma = 0.0f;
    s->valido = true;
}

/* ---------------- Estado del PPG ---------------- */
static bool     dedo;
static float    base;                ///< Primer valor tras apoyar el dedo (se resta para que el filtro arranque en 0)
static uint16_t asentado;            ///< Muestras desde que se apoyó el dedo
static float    y1, y2;              ///< Dos salidas anteriores del filtro
static uint32_t n_ppg;               ///< Contador de muestras
static uint32_t ult_pico_n;
static float    ult_pico_y;
static bool     hay_pico;
static float    bpm_filtrado;
static uint16_t bpm;

/* ---------------- Estado de la EDA y del resultado ---------------- */
static float    eda_ult;
static bool     eda_ok;
static int8_t   estres;
static float    c_pulsos, c_rango, c_media, c_score;

void fisio_iniciar(void){
    limpiar(&actual);
    limpiar(&previo);
    previo_ok = false;
    segundos = 0;
    dedo = false;
    estres = ESTRES_NADA;
    bpm = 0;
}

/** Pierde el dedo: el segmento en curso ya no sirve y el filtro se reinicia en el próximo apoyo. */
static void perder_dedo(void){
    dedo = false;
    actual.valido = false;
    hay_pico = false;
    bpm = 0;
}

/** Un máximo local del filtrado, ya con la distancia mínima respetada: cuenta un pulso y actualiza el BPM. */
static void pulso_nuevo(uint32_t n, float y){
    if(hay_pico && ((n - ult_pico_n) < PPG_DISTANCIA_MIN)){
        if(y > ult_pico_y){              // find_peaks se queda con el más alto de los que chocan
            ult_pico_n = n;
            ult_pico_y = y;
        }
        return;
    }
    if(hay_pico){
        uint32_t intervalo = n - ult_pico_n;                 // en muestras de 10 ms
        float inst = 6000.0f / (float)intervalo;
        if((inst >= (float)BPM_MIN) && (inst <= (float)BPM_MAX)){
            bpm_filtrado = (bpm_filtrado == 0.0f) ? inst : (bpm_filtrado + (inst - bpm_filtrado) * 0.25f);
            bpm = (uint16_t)(bpm_filtrado + 0.5f);
        }
    }
    actual.pulsos++;
    hay_pico = true;
    ult_pico_n = n;
    ult_pico_y = y;
}

void fisio_ppg(uint32_t ir){
    if(ir < MAX_IR_DEDO){
        if(dedo){
            perder_dedo();
        }
        actual.valido = false;
        return;
    }
    if(!dedo){
        dedo = true;
        base = (float)ir;
        asentado = 0;
        borrar(&hp1);
        borrar(&hp2);
        borrar(&lp1);
        borrar(&lp2);
        y1 = 0.0f;
        y2 = 0.0f;
        bpm_filtrado = 0.0f;
        hay_pico = false;
    }

    /* La luz reflejada baja cuando llega más sangre: se invierte para que el pulso sea un máximo */
    float x = base - (float)ir;
    float y = seccion(&lp2, seccion(&lp1, seccion(&hp2, seccion(&hp1, x))));
    n_ppg++;

    if(asentado < ESTRES_PPG_ASENTAR){
        asentado++;
        actual.valido = false;               // todavía hay transitorio del filtro: este segmento no vale
    }
    else if((y1 > y2) && (y1 >= y) && (y1 > 0.0f)){
        pulso_nuevo(n_ppg - 1u, y1);         // y1 es un máximo local positivo
    }
    y2 = y1;
    y1 = y;
}

void fisio_eda(float conductancia_us, bool contacto){
    eda_ult = conductancia_us;
    eda_ok = contacto;
    if(!contacto){
        actual.valido = false;
        return;
    }
    if(actual.n == 0){
        actual.min = conductancia_us;
        actual.max = conductancia_us;
    }
    else if(conductancia_us < actual.min){
        actual.min = conductancia_us;
    }
    else if(conductancia_us > actual.max){
        actual.max = conductancia_us;
    }
    actual.suma += conductancia_us;
    actual.n++;
}

/** Une los dos segmentos, calcula las tres características y clasifica. */
static void clasificar(void){
    float minimo = (previo.min < actual.min) ? previo.min : actual.min;
    float maximo = (previo.max > actual.max) ? previo.max : actual.max;
    c_pulsos = (float)(previo.pulsos + actual.pulsos);
    c_rango = maximo - minimo;
    c_media = (previo.suma + actual.suma) / (float)(previo.n + actual.n);
    c_score = stress_score(c_pulsos, c_rango, c_media);
    estres = (stress_predict(c_pulsos, c_rango, c_media) > 0) ? ESTRES_SI : ESTRES_NO;
}

void fisio_descartar_segmento(void){
    actual.valido = false;
}

bool fisio_segundo(void){
    segundos++;
    if(segundos < ESTRES_SEG_S){
        return false;
    }
    segundos = 0;

    bool bueno = actual.valido && dedo && (actual.n >= ESTRES_EDA_MIN_N);
    if(bueno && previo_ok){
        clasificar();
    }
    else{
        estres = ESTRES_NADA;                // ventana incompleta o inválida: no se clasifica
    }
    previo = actual;
    previo_ok = bueno;
    limpiar(&actual);
    return true;
}

int8_t   fisio_estres(void)     { return estres; }
uint16_t fisio_bpm(void)        { return bpm; }
float    fisio_eda_us(void)     { return eda_ult; }
bool     fisio_eda_valida(void) { return eda_ok; }

void fisio_ultimas(float *pulsos, float *rango, float *media, float *score){
    *pulsos = c_pulsos;
    *rango = c_rango;
    *media = c_media;
    *score = c_score;
}
