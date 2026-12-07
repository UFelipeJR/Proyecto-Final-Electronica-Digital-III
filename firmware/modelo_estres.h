/**
 * \file    modelo_estres.h
 * \brief   SVM lineal binaria de estrés (WESAD, 15 sujetos) con la estandarización ya incorporada.
 * \details Entradas en unidades físicas, SIN estandarizar otra vez: pulsos en 30 s, rango de EDA (uS) y media de EDA (uS).
 *          z >= 0 -> +1 (estrés); z < 0 -> -1 (no estrés). z no es una probabilidad. No es un dispositivo de diagnóstico.
 *          Coeficientes exportados en float32 (secciones 7 y 8 de la especificación del modelo).
 */
#ifndef MODELO_ESTRES_H
#define MODELO_ESTRES_H

static const float W_BVP       = 1.822595149e-01f;
static const float W_EDA_RANGE = 2.643343687e+00f;
static const float W_EDA_MEAN  = 2.572950348e-02f;
static const float BIAS        = -9.537023544e+00f;

static inline float stress_score(float peak_count, float eda_range, float eda_mean){
    return W_BVP * peak_count + W_EDA_RANGE * eda_range + W_EDA_MEAN * eda_mean + BIAS;
}

static inline int stress_predict(float peak_count, float eda_range, float eda_mean){
    return (stress_score(peak_count, eda_range, eda_mean) >= 0.0f) ? 1 : -1;
}

#endif
