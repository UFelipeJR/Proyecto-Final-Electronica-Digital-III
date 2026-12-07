/**
 * \file    ina226.h
 * \brief   Driver no bloqueante del INA226: tensión y corriente de la batería.
 */
#ifndef INA226_H
#define INA226_H

#include <stdint.h>
#include <stdbool.h>

/** Estados de la máquina del driver. */
typedef enum {
    INA_APAGADO = 0,    ///< 0: no iniciado
    INA_CONFIG,         ///< 1: escribiendo la configuración
    INA_REPOSO,         ///< 2: esperando la próxima consulta
    INA_LEE_FLAG,       ///< 3: preguntando si hay un resultado nuevo (flag de conversión lista)
    INA_LEE_V,          ///< 4: leyendo la tensión del bus
    INA_LEE_I,          ///< 5: leyendo la tensión del shunt
    INA_FALLO           ///< 6: un paso falló (módulo ausente o error de bus)
} ina_estado_t;

/** Configura el INA226 y arma la alarma periódica. Se llama antes de la sesión. */
void ina_iniciar(void);

/**
 * Se llama desde el loop cuando llega EV_BATERIA. El INA226 convierte de forma continua y
 * promedia ~1.13 s por resultado; cuando termina uno baja su pin ALERT (interrupción por flanco),
 * y solo entonces esta máquina lee tensión y corriente, así cada resultado se lee una vez.
 * Al terminar publica EV_BAT_LISTA.
 */
void ina_paso(uint32_t ev);

/** Estado actual de la máquina del driver. */
ina_estado_t ina_estado(void);

/** true si ya hay al menos una medición completa. */
bool ina_valida(void);

/** Última tensión de la batería, en mV. */
uint32_t ina_mv(void);

/** Última corriente, en mA (positiva = sale de la batería hacia la carga). */
int32_t ina_ma(void);

/** Última corriente, en µA (misma convención). Resolución: 2500 / INA_SHUNT_MOHM mA por cuenta. */
int32_t ina_ua(void);

/** Mediciones completas desde el arranque: si cambió, hay una lectura nueva. */
uint32_t ina_lecturas(void);

#endif
