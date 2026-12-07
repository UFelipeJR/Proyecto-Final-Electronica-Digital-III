/**
 * \file    pantalla.h
 * \brief   Interfaz gráfica de CalCamino: pantalla de configuración y pantalla de sesión.
 *
 * Cada pantalla es una lista de elementos (rectángulos y textos). Al cambiar de pantalla se
 * dibujan todos en orden; después solo se redibuja el elemento cuyo valor cambió, de a uno
 * por vez y sin bloquear.
 */
#ifndef PANTALLA_H
#define PANTALLA_H

#include <stdint.h>

/** Valor de batería que indica "aún sin estimación": se muestra como "---%". */
#define PANTALLA_BAT_DESCONOCIDA   255u

/** Pantallas disponibles. */
typedef enum {
    PANTALLA_CONFIG = 0,   ///< Peso y estatura del usuario
    PANTALLA_SESION,       ///< Pasos, kcal y batería
    PANTALLA_BATERIA_BAJA  ///< Aviso antes de apagar por batería agotada
} pantalla_modo_t;

/** Arranca en la pantalla de configuración y deja pendiente dibujarla. */
void pantalla_iniciar(void);

/** Cambia de pantalla: se redibuja completa. */
void pantalla_modo(pantalla_modo_t modo);

/**
 * Valores de la pantalla de configuración.
 * \param peso_kg      Peso a mostrar (3 cifras).
 * \param estatura_cm  Estatura a mostrar (3 cifras).
 * \param sel          Campo seleccionado: 0 = peso, 1 = estatura.
 */
void pantalla_config(uint16_t peso_kg, uint16_t estatura_cm, uint8_t sel);

/**
 * Valores de la pantalla de sesión.
 * \param pasos        Pasos de la sesión (se muestra hasta 99999).
 * \param distancia_m  Distancia en metros (se muestra en km con 2 decimales, hasta 99.99).
 * \param kcal         Gasto calórico en kcal enteras (se muestra hasta 9999).
 * \param bateria_pct  Porcentaje 0 a 100, o PANTALLA_BAT_DESCONOCIDA.
 */
void pantalla_actualizar(uint32_t pasos, uint32_t distancia_m, uint32_t kcal, uint8_t bateria_pct);

/** Solo depuración (MODO_DEPURACION): valor de pantalla_voltaje() cuando aún no hay medición ("-.--V"). */
#define PANTALLA_MV_DESCONOCIDO   0xFFFFFFFFu

/** Solo depuración (MODO_DEPURACION): tensión de la batería leída por el INA226, en mV (se muestra "4.12V" en la barra). */
void pantalla_voltaje(uint32_t mv);

/** Solo depuración (MODO_DEPURACION): valor de pantalla_corriente() cuando aún no hay medición. */
#define PANTALLA_MA_DESCONOCIDO   ((int32_t)0x7FFFFFFF)

/** Solo depuración (MODO_DEPURACION): corriente leída por el INA226, en mA (se muestra debajo de las tarjetas). */
void pantalla_corriente(int32_t ma);

/** Si el display está libre, dibuja el siguiente elemento pendiente. Se llama en cada vuelta del loop. */
void pantalla_paso(void);

#endif
