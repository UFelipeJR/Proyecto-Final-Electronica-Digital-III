/**
 * \file    bajo_consumo.h
 * \brief   Modo de bajo consumo permanente al agotarse la batería.
 * \details Se entra una sola vez, al terminar el aviso de "agotada". Queda encendido lo que cuesta poco y sirve:
 *          el RTC (marca de 1 s y hora), el INA226 (vigila la tensión) y el acelerómetro con el conteo de pasos.
 *          Se apagan la pantalla y su luz, los LEDs, el motor, el buzzer, el MAX30102, el GSR y el giroscopio; el MLX90614
 *          deja de consultarse. Se sale solo con un reinicio, cuando el INA226 ve que la batería se recuperó
 *          (BAT_SALIDA_PCT) o que ya no hay batería conectada (USB).
 */
#ifndef BAJO_CONSUMO_H
#define BAJO_CONSUMO_H

#include <stdbool.h>

/** Apaga todo lo que no hace falta. Si ya estaba activo no hace nada. */
void bajo_consumo_entrar(void);

/** Reinicia el equipo para que todos los sensores arranquen limpios. */
void bajo_consumo_salir(void);

bool bajo_consumo_activo(void);

#endif
