/**
 * \file    gsr.h
 * \brief   GSR (CJMCU-6701, ADC MCP3201) por SPI1 sin bloqueos.
 *
 * Una alarma periodica (60 Hz) baja CS y escribe una palabra de 16 bits; el SPI saca la trama
 * solo. Al llegar la palabra, la ISR del SPI (timeout de recepcion) sube CS, guarda la trama y
 * publica EV_GSR. El filtrado de la ventana se hace en el ciclo principal.
 */
#ifndef GSR_H
#define GSR_H

#include <stdint.h>
#include <stdbool.h>

void gsr_iniciar(void);

/**
 * Procesa UNA trama pendiente (se llama con EV_GSR): valida, extrae los 12 bits y filtra.
 * Devuelve true una de cada GSR_DECIMACION muestras filtradas (4 Hz): ahí hay un valor nuevo para el modelo.
 */
bool gsr_paso(void);

/** Deja de pedir muestras (el ADC y el módulo quedan sin uso). Una conversión en curso termina sola. */
void gsr_detener(void);

/** Conductancia de la piel en microsiemens (conversión provisional, sin calibrar; ver config.h). */
float gsr_conductancia_us(uint16_t cuentas);

/** true si las cuentas indican piel en contacto (ni sin contacto ni saturado). */
bool gsr_contacto(uint16_t cuentas);

bool     gsr_valido(void);        ///< la ultima trama fue valida (bit nulo en 0)
uint16_t gsr_crudo(void);         ///< ultima muestra de 12 bits
uint16_t gsr_filtrado(void);      ///< media movil de 12 muestras
uint32_t gsr_mv(void);            ///< valor filtrado en mV segun GSR_VREF_MV
uint32_t gsr_sobrescritas(void);  ///< tramas que llegaron antes de procesar la anterior
uint32_t gsr_fallos(void);        ///< conversiones que no terminaron antes del siguiente disparo

#endif
