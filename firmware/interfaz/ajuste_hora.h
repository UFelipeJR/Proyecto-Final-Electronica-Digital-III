/**
 * \file    ajuste_hora.h
 * \brief   Pantalla para ajustar la fecha y la hora del DS3231 con el encoder.
 * \details El giro cambia el valor del campo elegido (hora, minuto, día, mes, año) y el pulsador pasa al siguiente.
 *          Tras el año aparece GUARDAR / CANCELAR (el giro alterna) y el pulsador confirma. Guardar escribe el reloj
 *          con segundos en 0. Dejar la pantalla sin tocar vuelve al inicio sin guardar.
 */
#ifndef AJUSTE_HORA_H
#define AJUSTE_HORA_H

#include <stdbool.h>
#include <stdint.h>
#include "interfaz/pantalla.h"

extern const pantalla_t pantalla_ajuste_hora;

/** Carga la hora actual del reloj (o la de compilación si no responde), deja el primer campo y recalcula lo que se ve. */
void ajuste_hora_abrir(void);

/** Un clic del encoder: +1 o -1. */
void ajuste_hora_girar(int8_t paso);

/** Pulsación. Devuelve true cuando terminó (se guardó o se canceló) y hay que salir de la pantalla. */
bool ajuste_hora_pulsar(void);

#endif
