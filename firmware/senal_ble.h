/**
 * \file    senal_ble.h
 * \brief   Los LEDs muestran el estado del Bluetooth: titilan mientras empareja y quedan fijos al conectarse.
 * \details Etapa 1 del Bluetooth: solo se usa el pin STATE del HC-08 (alto = conectado); la UART no se toca.
 *          - La ISR de STATE solo reconoce el flanco y publica EV_BLE_STATE.
 *          - Con ese evento el main lee el pin y decide el estado: apagado (interruptor BLE en CONF), emparejado
 *            (LEDs fijos) o emparejando (LEDs titilando).
 *          - El titileo es una alarma que solo publica EV_LED_BLE; existe únicamente mientras se está emparejando
 *            y se detiene sola al conectarse o apagar el BLE. En cada EV_LED_BLE el main alterna los LEDs.
 */
#ifndef SENAL_BLE_H
#define SENAL_BLE_H

#include <stdbool.h>

typedef enum { BLE_APAGADO, BLE_EMPAREJANDO, BLE_EMPAREJADO } ble_estado_t;

/** Configura STATE con su interrupción por flancos y deja los LEDs según el estado. Después de actuadores_iniciar(). */
void senal_ble_iniciar(void);

/** Lee STATE y el interruptor BLE, y deja los LEDs como corresponde. Se llama con EV_BLE_STATE y al cambiar el interruptor. */
void senal_ble_actualizar(void);

/** Se llama con EV_LED_BLE: alterna los LEDs si se sigue emparejando. */
void senal_ble_paso(void);

ble_estado_t senal_ble_estado(void);

/** Vuelve a poner los LEDs como corresponde al estado actual (después de un patrón de aviso que los usó). */
void senal_ble_reponer(void);

/** Bajo consumo: apaga los LEDs y no los vuelve a usar. */
void senal_ble_bloquear(void);

#endif
