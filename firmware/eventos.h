/**
 * \file    eventos.h
 * \brief   Eventos pendientes entre las ISR y el ciclo principal.
 */
#ifndef EVENTOS_H
#define EVENTOS_H

#include <stdint.h>
#include <stdbool.h>

/** Cada evento es un bit. La ISR (o el callback de una alarma) lo publica y el main lo atiende. */
typedef enum {
    EV_ENCODER_GIRO = 1u << 0,   ///< El encoder giró (hay muestras en su cola)
    EV_BOTON_BORDE  = 1u << 1,   ///< El pulsador cambió de nivel: inicia el antirrebote
    EV_BOTON_TIMER  = 1u << 2,   ///< Venció el tiempo de antirrebote del pulsador
    EV_PANTALLA_FIN = 1u << 3,   ///< Terminó una transferencia a la pantalla (o hay que revisar el SPI)
    EV_LCD_TIMER    = 1u << 4,   ///< Venció una espera del arranque o del reposo del display
    EV_DATOS        = 1u << 5,   ///< Cambió algún dato que muestra la interfaz
    EV_INACTIVO     = 1u << 6,   ///< Venció una espera por inactividad: toca revisarla
    EV_CURSOR       = 1u << 7,   ///< Toca cambiar el cursor parpadeante del menú
    EV_PANTALLA     = 1u << 8,   ///< Hay elementos de la pantalla por dibujar
    EV_REPOSO       = 1u << 9,   ///< Se pidió dormir o despertar la pantalla
    EV_I2C          = 1u << 10,  ///< La máquina de los buses I2C tiene trabajo: terminó una transacción o hay una nueva
    EV_BATERIA      = 1u << 11,  ///< INA226: bajó su pin ALERT (hay un resultado nuevo) o toca reintentar la configuración
    EV_BAT_LISTA    = 1u << 12,  ///< INA226: terminó de leer tensión y corriente (hay que recalcular el %)
    EV_IMU_DATOS    = 1u << 13,  ///< BMI160: subió INT1 (la FIFO llegó a su marca)
    EV_IMU_TIMER    = 1u << 14,  ///< BMI160: venció una espera (arranque, reintento o vigilancia)
    EV_IMU_LOTE     = 1u << 15,  ///< Hay un lote de muestras del BMI160 listo para procesar
    EV_PASOS        = 1u << 16,  ///< Quedan muestras del lote por pasar por el detector de pasos
    EV_MAX_INT      = 1u << 17,  ///< MAX30102: bajó su pin INT
    EV_MAX_TIMER    = 1u << 18,  ///< MAX30102: venció la espera del reset
    EV_MAX_MUESTRA  = 1u << 19,  ///< MAX30102: hay una muestra del lote por procesar
    EV_GSR          = 1u << 20,  ///< Terminó una conversión del ADC del GSR (SPI1)
    EV_TICK_1S      = 1u << 21,  ///< Bajó SQW del DS3231: pasó un segundo exacto
    EV_ACT_FIN      = 1u << 22,  ///< Venció el tiempo de un pulso del motor o del buzzer
    EV_LED_BLE      = 1u << 23,  ///< Toca alternar los LEDs mientras el Bluetooth está emparejando
    EV_BLE_STATE    = 1u << 24,  ///< Cambió el pin STATE del HC-08 (conexión o desconexión)
    EV_ALERTA       = 1u << 25,  ///< Venció un paso de un patrón de aviso (batería, estrés, Bluetooth...)
    EV_VIGILANTE    = 1u << 26   ///< Toca alimentar el watchdog
} evento_t;

/** Publica uno o varios eventos. Se puede llamar desde una ISR. */
void eventos_publicar(uint32_t mascara);

/** Si el evento está pendiente lo limpia y devuelve true (prueba y limpia de forma atómica). */
bool eventos_atender(uint32_t evento);

/** Duerme hasta la próxima interrupción, solo si no hay eventos pendientes. */
void eventos_esperar(void);

#endif
