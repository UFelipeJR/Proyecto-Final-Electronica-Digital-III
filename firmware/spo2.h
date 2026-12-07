/**
 * \file    spo2.h
 * \brief   SpO2 con el MAX30102 por razón de razones (canal rojo e infrarrojo).
 * \details Para cada canal se estima la componente continua (DC) con un filtro lento y la alterna (AC) restando
 *          la DC y suavizando. Cada 3 s se calcula R = (AC_rojo / DC_rojo) / (AC_ir / DC_ir) con la energía de la
 *          AC en la ventana, y SpO2 = SPO2_A - SPO2_B * R. La recta es la genérica del MAX30102: sin calibrar
 *          contra un oxímetro de referencia es solo una estimación. Una muestra por llamada, sin ciclos ni esperas.
 */
#ifndef SPO2_H
#define SPO2_H

#include <stdint.h>
#include <stdbool.h>

void spo2_iniciar(void);

/** Una muestra de los dos canales (100 por segundo). */
void spo2_muestra(uint32_t rojo, uint32_t ir);

/** SpO2 suavizada en %, de 70 a 100; 0 si no hay dedo o aún no hay medida válida. */
uint8_t spo2_porcentaje(void);

/** Última razón R válida (para calibrar), 0 si no hay. */
float spo2_razon(void);

/** Índice de perfusión del infrarrojo (AC/DC) de la última ventana, en fracción (0.01 = 1 %). */
float spo2_perfusion(void);

#endif
