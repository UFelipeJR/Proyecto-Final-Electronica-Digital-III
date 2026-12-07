/**
 * \file    eventos.h
 * \brief   Eventos pendientes entre las ISR y el ciclo principal.
 */
#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>
#include <stdbool.h>

/** Cada evento es un bit. Esta lista crecerá a medida que se agreguen drivers. */
typedef enum {
    EV_ENCODER_GIRO  = 1u << 0,   ///< El encoder giró (hay datos en su cola)
    EV_BOTON_BORDE   = 1u << 1,   ///< El pulsador cambió de nivel: inicia el antirrebote
    EV_IMU_DATOS     = 1u << 2,   ///< El BMI160 avisó que hay muestras por leer
    EV_I2C           = 1u << 3,   ///< La máquina del bus I2C tiene trabajo: terminó una transacción o hay una nueva
    EV_BATERIA       = 1u << 4,   ///< Toca medir el voltaje de la batería
    EV_PANTALLA_FIN  = 1u << 5,   ///< Terminó una transferencia a la pantalla
    EV_BOTON_TIMER   = 1u << 6,   ///< Venció el tiempo de antirrebote del pulsador
    EV_IMU_TIMER     = 1u << 7,   ///< Venció la espera de arranque del BMI160
    EV_IMU_LOTE      = 1u << 8,    ///< Hay un lote de muestras del BMI160 listo para procesar
    EV_PASOS         = 1u << 9,   ///< Hay muestras del lote por procesar en el detector de pasos
    EV_LCD_TIMER     = 1u << 10   ///< Venció una espera del arranque del display

} evento_t;



/** Publica uno o varios eventos. Se puede llamar desde una ISR. */
void eventos_publicar(uint32_t mascara);

/** Devuelve todos los eventos pendientes y los limpia (de forma atómica). */
uint32_t eventos_tomar(void);

/** Duerme hasta la próxima interrupción, solo si no hay eventos pendientes. */
void eventos_esperar(void);

#endif