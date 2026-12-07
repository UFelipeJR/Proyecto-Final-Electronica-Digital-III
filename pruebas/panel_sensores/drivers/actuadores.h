/**
 * \file    actuadores.h
 * \brief   LEDs, buzzer y motor vibrador, cada uno con un NPN. Todo por hardware (GPIO y PWM): no espera nada.
 */
#ifndef ACTUADORES_H
#define ACTUADORES_H

#include <stdint.h>
#include <stdbool.h>

typedef enum { ACT_LEDS, ACT_BUZZER, ACT_MOTOR, ACT_N } actuador_t;

void actuadores_iniciar(void);                        ///< todo apagado
void actuadores_poner(actuador_t a, bool encendido);
void actuadores_alternar(actuador_t a);
bool actuadores_encendido(actuador_t a);

#endif
