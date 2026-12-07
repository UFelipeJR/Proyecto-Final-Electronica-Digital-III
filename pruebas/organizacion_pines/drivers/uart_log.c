/**
 * \file    uart_log.c
 * \brief   Implementación del registro por UART0 con DMA.
 */
#include "uart_log.h"
#include <string.h>
#include "config.h"
#include "hardware/uart.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"

static char tx[LOG_LINEA_MAX];   ///< Copia de la línea en curso: el DMA la lee de aquí
static uint canal_dma;

void uart_log_init(void){
    uart_init(LOG_UART, LOG_BAUD);                       // 8N1; también deja activas las peticiones al DMA
    gpio_set_function(LOG_TX_PIN, GPIO_FUNC_UART);

    canal_dma = (uint)dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config(canal_dma);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, uart_get_dreq(LOG_UART, true));
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    dma_channel_configure(canal_dma, &c, &uart_get_hw(LOG_UART)->dr, tx, 0, false);
}

bool uart_log_enviar(const char *linea){
    if(dma_channel_is_busy(canal_dma)){
        return false;                                    // el envío anterior sigue en curso
    }
    size_t n = strlen(linea);
    if(n >= LOG_LINEA_MAX){
        n = LOG_LINEA_MAX - 1u;
    }
    memcpy(tx, linea, n);
    dma_channel_transfer_from_buffer_now(canal_dma, tx, (uint32_t)n);   // arranca y vuelve
    return true;
}

bool uart_log_inactivo(void){
    return !dma_channel_is_busy(canal_dma) && !(uart_get_hw(LOG_UART)->fr & UART_UARTFR_BUSY_BITS);
}
