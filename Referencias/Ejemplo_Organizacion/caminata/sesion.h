/**
 * \file    sesion.h
 * \brief   Sesión de caminata y parámetros del usuario.
 * \details Estados: CFG_PESO -> CFG_ESTATURA -> ACTIVA -> CFG_PESO ...
 *          En configuración el encoder ajusta el parámetro seleccionado y el botón
 *          pasa al siguiente. Al entrar a ACTIVA la sesión empieza con los acumulados en cero.
 */
#ifndef SESION_H
#define SESION_H

#include <stdint.h>

typedef enum {
    SESION_CFG_PESO = 0,   ///< 0: ajustando el peso
    SESION_CFG_ESTATURA,   ///< 1: ajustando la estatura
    SESION_ACTIVA          ///< 2: sesión en curso
} sesion_estado_t;

/** Estado inicial: configuración del peso, con los valores por defecto. */
void sesion_init(void);

/** Un clic del encoder (+1 o -1): ajusta el parámetro seleccionado; en ACTIVA se ignora. */
void sesion_giro(int8_t paso);

/** Pulsación confirmada: peso -> estatura -> sesión (en cero) -> peso. */
void sesion_boton(void);

/** Estado actual: configurando peso, configurando estatura o sesión activa. */
sesion_estado_t sesion_estado(void);

/** Peso configurado, en kg. */
uint16_t sesion_peso(void);

/** Estatura configurada, en cm. */
uint16_t sesion_estatura(void);

/** Pasos de la sesión actual (0 si no hay sesión activa). */
uint32_t sesion_pasos(void);

/** Distancia estimada de la sesión, en metros (pasos x 0.415 x estatura). */
uint32_t sesion_distancia_m(void);

/** Gasto calórico de la sesión actual, en kcal enteras (modelo provisional). */
uint32_t sesion_kcal(void);

#endif
