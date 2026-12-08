/**
 * \file    ble_tx.h
 * \brief   Envío de la trama de telemetría al HC-08 por UART1, con DMA: no bloquea ni usa interrupciones.
 * \details Se manda una trama por segundo (con la marca de 1 s) y solo si el Bluetooth está habilitado en CONF, el HC-08
 *          está conectado (pin STATE) y no se está en bajo consumo. Si la trama anterior no ha terminado de salir, se salta.
 */
#ifndef BLE_TX_H
#define BLE_TX_H

#include <stdbool.h>

/** Configura UART1 (GP8 TX, GP9 RX) y reserva el canal de DMA. */
void ble_tx_iniciar(void);

/** Se llama con EV_TICK_1S, después de actualizar los datos. Devuelve true si empezó a mandar una trama. */
bool ble_tx_paso(void);

#endif
