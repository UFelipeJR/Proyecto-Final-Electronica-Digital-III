/**
 * \file    uart_log.h
 * \brief   Salida de registro por UART0, enviada por DMA (sin esperas activas).
 * \details Sirve para sacar datos cuando el Pico va alimentado por la batería y no hay USB
 *          (por ejemplo, las mediciones de potencia). A diferencia de printf sobre UART, no
 *          espera a que haya espacio en el FIFO: copia la línea a un buffer propio, arranca
 *          el DMA y sigue. Si el DMA todavía está ocupado, devuelve false y quien llama
 *          reintenta en otra vuelta del loop.
 */
#ifndef UART_LOG_H
#define UART_LOG_H

#include <stdbool.h>

/** Configura UART0 (8N1, LOG_BAUD, TX en LOG_TX_PIN) y su canal DMA. Se llama antes de la sesión. */
void uart_log_init(void);

/**
 * Envía una línea terminada en '\0' (se trunca a LOG_LINEA_MAX - 1 caracteres). La cadena
 * se copia, así que quien llama puede reutilizarla enseguida.
 * Devuelve false si el envío anterior todavía no terminó.
 */
bool uart_log_enviar(const char *linea);

/** true si no hay nada enviándose: ni el DMA ni el FIFO ni el registro de salida de la UART. */
bool uart_log_inactivo(void);

#endif
