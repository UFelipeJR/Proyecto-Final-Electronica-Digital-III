/**
 * \file    hc08.h
 * \brief   HC-08 (BLE) en UART1 por interrupciones, con su pin STATE.
 *
 * RX: la ISR mete los bytes en una cola y publica EV_BLE_RX; el ciclo principal saca UN byte por
 * llamada y arma lineas. TX: un mensaje a la vez, la ISR de TX lo va sacando byte a byte.
 * Protocolo de prueba (igual que Blutu&Corazon/prueba_hc08): "PING" -> "PONG\n", otra linea -> "OK\n".
 * Sin conexion, cada segundo envia "AT" y espera "OK" para saber si el modulo esta presente.
 */
#ifndef HC08_H
#define HC08_H

#include <stdint.h>
#include <stdbool.h>

void hc08_iniciar(void);

/** Se llama con EV_BLE_RX, EV_BLE_STATE y EV_TICK_1S. */
void hc08_paso(uint32_t ev);

/** Pide enviar un texto (max 31 bytes). false si todavia esta enviando el anterior. */
bool hc08_enviar(const char *texto);

bool        hc08_conectado(void);       ///< STATE en alto
bool        hc08_presente(void);        ///< conectado, o contesto "OK" a un AT
const char *hc08_ultima(void);          ///< ultima linea recibida, en mayusculas
const char *hc08_recientes(void);       ///< ultimos caracteres recibidos (crudos, no imprimibles como .)
uint32_t    hc08_rx_bytes(void);
uint32_t    hc08_tx_mensajes(void);
uint32_t    hc08_perdidos(void);        ///< bytes descartados por cola llena
uint32_t    hc08_errores(void);         ///< bytes con error de trama/paridad/overrun/break
uint32_t    hc08_err_fe(void);          ///< error de trama
uint32_t    hc08_err_be(void);          ///< break
uint32_t    hc08_err_pe(void);          ///< paridad
uint32_t    hc08_err_oe(void);          ///< overrun

#endif
