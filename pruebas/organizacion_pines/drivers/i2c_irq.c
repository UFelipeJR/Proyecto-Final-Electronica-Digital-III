/**
 * \file    i2c_irq.c
 * \brief   Implementación del bus I2C0 por interrupciones.
 */
#include "i2c_irq.h"
#include "config.h"
#include "eventos.h"
#include "caminata/buffer.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

#define HW          (i2c_get_hw(i2c0))
#define COLA_CAP    8u                          ///< Transacciones que caben en la cola (potencia de 2)

typedef enum { BUS_LIBRE, BUS_OCUPADO } estado_bus_t;

static i2c_trans_t almacen_cola[COLA_CAP];
static buffer_t cola_trans;
static estado_bus_t estado_bus;                 ///< Solo lo usa el ciclo principal
static i2c_trans_t actual;                      ///< Transacción en curso

/* Progreso de la transacción en curso (lo usa la ISR) */
static volatile uint16_t idx_cmd;               ///< Palabras de comando ya enviadas a la FIFO
static volatile uint8_t  rx_rec;                ///< Bytes ya recibidos
static volatile bool     stop_visto;            ///< El bus vio la condición STOP
static volatile bool     abortada;              ///< El hardware abortó la transacción
static volatile uint32_t causa_abort;           ///< Registro con la causa del aborto

/* Resultado (lo deja la ISR, lo lee el ciclo principal) */
static volatile bool            terminada;
static volatile i2c_resultado_t resultado;

/* Plazo de la transacción en curso */
static volatile bool vencido;                   ///< Lo pone la alarma si se agotó el plazo
static alarm_id_t    alarma_timeout;            ///< Alarma del pool por defecto (las de hardware ya están reclamadas)
static uint32_t      timeouts;                  ///< Transacciones abortadas por plazo

/** ISR del bus I2C0: mueve un byte por llamada. No espera nada. */
static void i2c_isr(void){
    uint32_t st = HW->intr_stat;

    if(st & I2C_IC_INTR_STAT_R_TX_ABRT_BITS){
        causa_abort = HW->tx_abrt_source;
        (void)HW->clr_tx_abrt;                              // leer este registro limpia el aborto
        abortada = true;
        HW->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS; // ya no se envía nada más
    }

    if((st & I2C_IC_INTR_STAT_R_TX_EMPTY_BITS) && !abortada){
        uint16_t total = (uint16_t)(actual.n_esc + actual.n_lec);
        uint32_t palabra;
        if(idx_cmd < actual.n_esc){
            palabra = actual.esc[idx_cmd];                  // byte a escribir
        }
        else{
            palabra = I2C_IC_DATA_CMD_CMD_BITS;             // orden de lectura
            if((idx_cmd == actual.n_esc) && (actual.n_esc != 0)){
                palabra |= I2C_IC_DATA_CMD_RESTART_BITS;    // pasa de escribir a leer
            }
        }
        if(idx_cmd == (uint16_t)(total - 1u)){
            palabra |= I2C_IC_DATA_CMD_STOP_BITS;           // última palabra: cierra con STOP
        }
        HW->data_cmd = palabra;
        idx_cmd++;
        if(idx_cmd == total){
            HW->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS;   // todo enviado: se silencia TX_EMPTY
        }
    }

    if(st & I2C_IC_INTR_STAT_R_RX_FULL_BITS){
        uint8_t dato = (uint8_t)HW->data_cmd;               // leer data_cmd saca un byte de la FIFO
        if(rx_rec < actual.n_lec){
            actual.lec[rx_rec] = dato;
            rx_rec++;
        }
    }

    if(st & I2C_IC_INTR_STAT_R_STOP_DET_BITS){
        (void)HW->clr_stop_det;
        stop_visto = true;
    }

    if(!terminada && stop_visto && (abortada || (rx_rec == actual.n_lec))){
        HW->intr_mask = 0;                                  // nada más que atender
        if(!abortada){
            resultado = I2C_OK;
        }
        else if(causa_abort & (I2C_IC_TX_ABRT_SOURCE_ABRT_7B_ADDR_NOACK_BITS |
                               I2C_IC_TX_ABRT_SOURCE_ABRT_TXDATA_NOACK_BITS)){
            resultado = I2C_NACK;
        }
        else{
            resultado = I2C_ERROR;
        }
        terminada = true;
        eventos_publicar(EV_I2C);                           // avisa al ciclo principal
    }
}

/** Se agotó el plazo (corre en la IRQ del pool de alarmas): solo avisa al ciclo principal. */
static int64_t timeout_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    vencido = true;
    eventos_publicar(EV_I2C);
    return 0;                       // no se repite
}

/** Arranca la transacción guardada en `actual`. Solo se llama con el bus libre. */
static void iniciar(void){
    HW->enable = 0;                 // la dirección destino solo se cambia con el controlador apagado
    HW->tar = actual.dir;
    HW->enable = 1;
    (void)HW->clr_intr;             // borra banderas de la transacción anterior

    idx_cmd = 0;
    rx_rec = 0;
    stop_visto = false;
    abortada = false;
    terminada = false;
    vencido = false;

    uint32_t mascara = I2C_IC_INTR_MASK_M_TX_EMPTY_BITS | I2C_IC_INTR_MASK_M_TX_ABRT_BITS  | I2C_IC_INTR_MASK_M_STOP_DET_BITS;
    if(actual.n_lec != 0){
        mascara |= I2C_IC_INTR_MASK_M_RX_FULL_BITS;
    }
    alarma_timeout = add_alarm_in_ms(I2C_TIMEOUT_MS, timeout_cb, NULL, true);
    HW->intr_mask = mascara;        // TX_EMPTY salta de inmediato: la ISR arranca sola
}

void i2c_irq_init(void){
    buffer_init(&cola_trans, almacen_cola, sizeof(i2c_trans_t), COLA_CAP);
    estado_bus = BUS_LIBRE;
    terminada = false;

    i2c_init(i2c0, I2C_FREC_HZ);
    gpio_set_function_masked(I2C_MASK, GPIO_FUNC_I2C);

    HW->intr_mask = 0;              // el hardware arranca con interrupciones activas: se apagan todas
    irq_set_exclusive_handler(I2C0_IRQ, i2c_isr);
    irq_set_enabled(I2C0_IRQ, true);
}

bool i2c_irq_encolar(const i2c_trans_t *t){
    if((t->n_esc > I2C_ESC_MAX) || ((t->n_esc + t->n_lec) == 0) || ((t->n_lec != 0) && (t->lec == NULL))){
        return false;               // transacción mal formada
    }
    if(!buffer_escribir(&cola_trans, t)){
        return false;               // cola llena: queda contado en perdidas
    }
    eventos_publicar(EV_I2C);
    return true;
}

void i2c_irq_paso(void){
    /* Paso 1: ¿terminó la transacción en curso, o se le agotó el plazo? */
    if(estado_bus == BUS_OCUPADO){
        if(!terminada && vencido){
            HW->intr_mask = 0;      // se deja de atender el bus
            HW->enable = 0;         // apagar el controlador corta lo que tenga a medias
            if(!terminada){         // (la ISR pudo terminar justo antes de silenciarse)
                resultado = I2C_ERROR;
                terminada = true;
                timeouts++;
            }
        }
        if(terminada){
            cancel_alarm(alarma_timeout);
            i2c_fin_t fin = actual.fin;
            void *ctx = actual.ctx;
            i2c_resultado_t res = resultado;
            terminada = false;
            estado_bus = BUS_LIBRE;
            if(fin != NULL){
                fin(ctx, res);      // se ejecuta aquí, en el ciclo principal
            }
        }
    }

    /* Paso 2: ¿se puede arrancar la siguiente? */
    if(estado_bus == BUS_LIBRE){
        if(buffer_leer(&cola_trans, &actual)){
            estado_bus = BUS_OCUPADO;
            iniciar();
        }
    }
}

bool i2c_irq_inactivo(void){
    return (estado_bus == BUS_LIBRE) && (buffer_cantidad(&cola_trans) == 0);
}

uint32_t i2c_irq_timeouts(void){
    return timeouts;
}

uint32_t i2c_irq_perdidas(void){
    return buffer_perdidos(&cola_trans);
}