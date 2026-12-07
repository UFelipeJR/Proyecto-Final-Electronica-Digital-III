/**
 * \file    hc08.c
 * \brief   HC-08 por UART1: RX y TX por interrupciones, STATE por flancos.
 */
#include "hc08.h"
#include <ctype.h>
#include <string.h>
#include "config.h"
#include "eventos.h"
#include "caminata/buffer.h"
#include "hardware/uart.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

#define RX_CAP      64u          ///< potencia de 2
#define MSG_MAX     32u
#define LINEA_MAX   24u
#define SONDEOS_MAX 3u           ///< AT sin respuesta antes de dar el modulo por ausente

/* ISR -> main */
static uint8_t  rx_almacen[RX_CAP];
static buffer_t rx_cola;
static volatile uint32_t rx_total, errores;
static volatile uint32_t err_fe, err_be, err_pe, err_oe;

/* TX: el mensaje entra completo en la FIFO (32 bytes) y una alarma avisa cuando ya salio */
static volatile bool     tx_activo;
static volatile uint32_t tx_total;

/* Solo el ciclo principal */
static char    linea[LINEA_MAX];
static uint8_t linea_n;
static char    ultima[LINEA_MAX];
static char    recientes[LINEA_MAX];     ///< ventana de los ultimos bytes, sin esperar fin de linea
static bool    conectado, presente;
static uint8_t sondeos;


/** ISR de UART1: vacia la FIFO de RX (maximo 32 bytes). */
static void uart_isr(void){
    uart_hw_t *hw = uart_get_hw(BLE_UART);
    uint32_t mis = hw->mis;

    if(mis & (UART_UARTMIS_RXMIS_BITS | UART_UARTMIS_RTMIS_BITS)){
        while(!(hw->fr & UART_UARTFR_RXFE_BITS)){
            uint32_t d = hw->dr;
            if(d & 0xF00u){
                errores++;                       // error de trama, paridad, break u overrun
                if(d & UART_UARTDR_FE_BITS){ err_fe++; }
                if(d & UART_UARTDR_BE_BITS){ err_be++; }
                if(d & UART_UARTDR_PE_BITS){ err_pe++; }
                if(d & UART_UARTDR_OE_BITS){ err_oe++; }
            }
            else{
                uint8_t b = (uint8_t)d;
                buffer_escribir(&rx_cola, &b);   // si esta llena, queda contado en perdidos
                rx_total++;
            }
        }
        eventos_publicar(EV_BLE_RX);
    }
}

/** ISR de STATE (handler por mascara). */
static void state_isr(void){
    uint32_t ev = gpio_get_irq_event_mask(BLE_STATE_PIN);
    if(ev == 0){
        return;
    }
    gpio_acknowledge_irq(BLE_STATE_PIN, ev);
    eventos_publicar(EV_BLE_STATE);
}

void hc08_iniciar(void){
    buffer_init(&rx_cola, rx_almacen, 1, RX_CAP);

    uart_init(BLE_UART, BLE_BAUD);
    gpio_set_function(BLE_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(BLE_RX_PIN, GPIO_FUNC_UART);
    gpio_pull_up(BLE_RX_PIN);                  // reposo en alto aunque nadie maneje la linea
    uart_set_format(BLE_UART, 8, 1, UART_PARITY_NONE);
    uart_set_hw_flow(BLE_UART, false, false);
    uart_get_hw(BLE_UART)->imsc = UART_UARTIMSC_RXIM_BITS | UART_UARTIMSC_RTIM_BITS;
    irq_set_exclusive_handler(UART1_IRQ, uart_isr);
    irq_set_enabled(UART1_IRQ, true);

    gpio_init(BLE_STATE_PIN);
    gpio_set_dir(BLE_STATE_PIN, GPIO_IN);
    gpio_pull_down(BLE_STATE_PIN);
    gpio_add_raw_irq_handler_masked(BLE_STATE_MASK, state_isr);
    gpio_set_irq_enabled(BLE_STATE_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

    memset(recientes, ' ', LINEA_MAX - 1u);
    recientes[LINEA_MAX - 1u] = '\0';
    conectado = ((gpio_get_all() & BLE_STATE_MASK) != 0);
    presente = conectado;
}

/** Vence el tiempo que tarda en salir el mensaje por la linea: se puede enviar otro. */
static int64_t tx_fin_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    tx_activo = false;
    return 0;
}

bool hc08_enviar(const char *texto){
    if(tx_activo || (texto == NULL)){
        return false;
    }
    size_t n = strnlen(texto, MSG_MAX - 1u);
    if(n == 0){
        return false;
    }
    tx_activo = true;
    tx_total++;
    /* La FIFO esta vacia (tx_activo estaba en false) y el mensaje cabe: no espera nada. */
    uart_write_blocking(BLE_UART, (const uint8_t *)texto, n);
    /* A 9600 baudios cada byte tarda ~1.05 ms: 2 ms por byte deja margen */
    add_alarm_in_ms((uint32_t)(n * 2u + 2u), tx_fin_cb, NULL, true);
    return true;
}

/** Procesa un byte recibido: arma la linea y, al cerrarla, responde. */
static void procesar_byte(uint8_t b){
    /* Ventana de lo ultimo recibido: corre una posicion y agrega el byte al final */
    memmove(recientes, recientes + 1, LINEA_MAX - 2u);
    recientes[LINEA_MAX - 2u] = ((b >= 32u) && (b < 127u)) ? (char)toupper((int)b) : '.';
    recientes[LINEA_MAX - 1u] = '\0';
    if(b == '\r'){
        return;
    }
    if(b == '\n'){
        linea[linea_n] = '\0';
        if(linea_n != 0){
            memcpy(ultima, linea, (size_t)linea_n + 1u);
            if(conectado){
                hc08_enviar((strcmp(linea, "PING") == 0) ? "PONG\n" : "OK\n");
            }
        }
        linea_n = 0;
        return;
    }
    if(linea_n < (LINEA_MAX - 1u)){
        linea[linea_n] = (char)toupper((int)b);
        linea_n++;
        linea[linea_n] = '\0';
    }
    /* Respuesta al AT: "OK" puede llegar sin salto de linea */
    if(!conectado && (linea_n >= 2u) && (linea[linea_n - 2u] == 'O') && (linea[linea_n - 1u] == 'K')){
        presente = true;
        sondeos = 0;
        linea_n = 0;
    }
}

void hc08_paso(uint32_t ev){
    if(ev & EV_BLE_STATE){
        conectado = ((gpio_get_all() & BLE_STATE_MASK) != 0);
        linea_n = 0;                                 // se descarta una linea a medias
        if(conectado){
            presente = true;
            sondeos = 0;
        }
    }

    if(ev & EV_BLE_RX){
        uint8_t b;
        if(buffer_leer(&rx_cola, &b)){
            procesar_byte(b);
            if(buffer_cantidad(&rx_cola) != 0){
                eventos_publicar(EV_BLE_RX);         // quedan mas: volver en la proxima vuelta
            }
        }
    }

    if((ev & EV_TICK_1S) && !conectado){
        if(sondeos < 255u){
            sondeos++;
        }
        if(sondeos > SONDEOS_MAX){
            presente = false;                        // no contesta el AT
        }
        hc08_enviar("AT");
    }
}

bool        hc08_conectado(void)    { return conectado; }
bool        hc08_presente(void)     { return presente || conectado; }
const char *hc08_ultima(void)       { return ultima; }
uint32_t    hc08_rx_bytes(void)     { return rx_total; }
uint32_t    hc08_tx_mensajes(void)  { return tx_total; }
uint32_t    hc08_perdidos(void)     { return buffer_perdidos(&rx_cola); }
uint32_t    hc08_errores(void)      { return errores; }
uint32_t    hc08_err_fe(void)       { return err_fe; }
uint32_t    hc08_err_be(void)       { return err_be; }
uint32_t    hc08_err_pe(void)       { return err_pe; }
uint32_t    hc08_err_oe(void)       { return err_oe; }
const char *hc08_recientes(void)    { return recientes; }
