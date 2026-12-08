/**
 * \file    fisio.h
 * \brief   Procesamiento fisiológico: pulsos del MAX30102, conductancia del GSR y detección de estrés.
 * \details Ventana de 30 s con desplazamiento de 15 s, hecha con dos segmentos de 15 s: cada uno guarda los pulsos,
 *          el mínimo, el máximo y la suma de la EDA. Al cerrar un segmento (cada 15 marcas de 1 s del DS3231) se une
 *          con el anterior y, si los dos son válidos, se clasifica con modelo_estres.h. Todo se procesa una muestra
 *          por llamada, sin ciclos y sin esperas; no depende del hardware.
 */
#ifndef FISIO_H
#define FISIO_H

#include <stdint.h>
#include <stdbool.h>

/** Estado del detector: -1 no estrés, 0 datos insuficientes o inválidos, +1 estrés. */
#define ESTRES_NO     (-1)
#define ESTRES_NADA   0
#define ESTRES_SI     1

void fisio_iniciar(void);

/** Una muestra del infrarrojo del MAX30102 (100 muestras por segundo). */
void fisio_ppg(uint32_t ir);

/** El brazo se movió con fuerza: el segmento de 15 s en curso no sirve para clasificar el estrés. */
void fisio_descartar_segmento(void);

/** Una muestra de EDA a 4 Hz: conductancia en uS y si hay contacto con la piel. */
void fisio_eda(float conductancia_us, bool contacto);

/** Marca de 1 s. Devuelve true cuando cerró un segmento y volvió a evaluar el estrés (el estado puede haber cambiado). */
bool fisio_segundo(void);

int8_t   fisio_estres(void);
uint16_t fisio_bpm(void);          ///< Pulso suavizado en BPM; 0 si no hay dedo o aún no hay medida
float    fisio_eda_us(void);       ///< Última conductancia, en uS
bool     fisio_eda_valida(void);   ///< La última muestra de EDA tuvo contacto

/** Últimas características y puntaje calculados (para registrar por serial en las pruebas). */
void fisio_ultimas(float *pulsos, float *rango, float *media, float *score);

#endif
