/**
 * \file    ble_tx.c
 * \brief   Envío de la trama por UART1 con DMA.
 */
#include "ble_tx.h"
#include "config.h"
#include "trama.h"
#include "sensores.h"
#include "senal_ble.h"
#include "bajo_consumo.h"
#include "interfaz/menu.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/uart.h"

static int  canal = -1;                 ///< Canal de DMA (-1 si no hubo uno libre)
static char buffer[TRAMA_MAX];          ///< La trama; el DMA la lee mientras sale

void ble_tx_iniciar(void){
    uart_init(BLE_UART, BLE_BAUD);
    gpio_set_function(BLE_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(BLE_RX_PIN, GPIO_FUNC_UART);          // RX sin uso por ahora (el HC-08 podría contestar comandos)
    uart_set_format(BLE_UART, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(BLE_UART, true);
    canal = dma_claim_unused_channel(false);
}

bool ble_tx_paso(void){
    if((canal < 0) || !menu_ble_habilitado() || (senal_ble_estado() != BLE_EMPAREJADO) || bajo_consumo_activo()){
        return false;
    }
    if(dma_channel_is_busy((uint)canal)){
        return false;                                       // la trama anterior aún está saliendo
    }
    size_t n = sensores_trama(buffer, sizeof buffer);
    if(n == 0u){
        return false;
    }
    dma_channel_config c = dma_channel_get_default_config((uint)canal);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, uart_get_dreq(BLE_UART, true));
    dma_channel_configure((uint)canal, &c, &uart_get_hw(BLE_UART)->dr, buffer, (uint32_t)n, true);
    return true;
}
