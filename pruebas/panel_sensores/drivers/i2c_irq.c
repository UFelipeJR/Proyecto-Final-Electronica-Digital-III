/**
 * \file    i2c_irq.c
 * \brief   Implementacion de los buses I2C0 e I2C1 por interrupciones (un contexto por bus).
 */
#include "i2c_irq.h"
#include "config.h"
#include "eventos.h"
#include "caminata/buffer.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"

#define COLA_CAP    8u                          ///< Transacciones que caben en la cola de cada bus (potencia de 2)

typedef enum { BUS_LIBRE, BUS_OCUPADO } estado_bus_t;

/** Todo lo de un bus. Los campos volatile los comparten la ISR y el ciclo principal. */
typedef struct {
    i2c_inst_t *inst;
    uint        irq;
    i2c_trans_t almacen[COLA_CAP];
    buffer_t    cola;
    estado_bus_t estado;                        ///< Solo lo usa el ciclo principal
    i2c_trans_t actual;                         ///< Transaccion en curso
    volatile uint16_t idx_cmd;
    volatile uint8_t  rx_rec;
    volatile bool     stop_visto;
    volatile bool     abortada;
    volatile uint32_t causa_abort;
    volatile bool            terminada;
    volatile i2c_resultado_t resultado;
    volatile bool vencido;
    alarm_id_t    alarma;
    uint32_t      timeouts;
} bus_t;

static bus_t buses[I2C_BUSES];

/** ISR comun: mueve un byte por llamada. No espera nada. */
static void isr_bus(bus_t *b){
    i2c_hw_t *hw = i2c_get_hw(b->inst);
    uint32_t st = hw->intr_stat;

    if(st & I2C_IC_INTR_STAT_R_TX_ABRT_BITS){
        b->causa_abort = hw->tx_abrt_source;
        (void)hw->clr_tx_abrt;                              // leer este registro limpia el aborto
        b->abortada = true;
        hw->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS; // ya no se envia nada mas
    }

    if((st & I2C_IC_INTR_STAT_R_TX_EMPTY_BITS) && !b->abortada){
        uint16_t total = (uint16_t)(b->actual.n_esc + b->actual.n_lec);
        uint32_t palabra;
        if(b->idx_cmd < b->actual.n_esc){
            palabra = b->actual.esc[b->idx_cmd];            // byte a escribir
        }
        else{
            palabra = I2C_IC_DATA_CMD_CMD_BITS;             // orden de lectura
            if((b->idx_cmd == b->actual.n_esc) && (b->actual.n_esc != 0)){
                palabra |= I2C_IC_DATA_CMD_RESTART_BITS;    // pasa de escribir a leer
            }
        }
        if(b->idx_cmd == (uint16_t)(total - 1u)){
            palabra |= I2C_IC_DATA_CMD_STOP_BITS;           // ultima palabra: cierra con STOP
        }
        hw->data_cmd = palabra;
        b->idx_cmd++;
        if(b->idx_cmd == total){
            hw->intr_mask &= ~I2C_IC_INTR_MASK_M_TX_EMPTY_BITS;
        }
    }

    if(st & I2C_IC_INTR_STAT_R_RX_FULL_BITS){
        uint8_t dato = (uint8_t)hw->data_cmd;
        if(b->rx_rec < b->actual.n_lec){
            b->actual.lec[b->rx_rec] = dato;
            b->rx_rec++;
        }
    }

    if(st & I2C_IC_INTR_STAT_R_STOP_DET_BITS){
        (void)hw->clr_stop_det;
        b->stop_visto = true;
    }

    if(!b->terminada && b->stop_visto && (b->abortada || (b->rx_rec == b->actual.n_lec))){
        hw->intr_mask = 0;
        if(!b->abortada){
            b->resultado = I2C_OK;
        }
        else if(b->causa_abort & (I2C_IC_TX_ABRT_SOURCE_ABRT_7B_ADDR_NOACK_BITS |
                                  I2C_IC_TX_ABRT_SOURCE_ABRT_TXDATA_NOACK_BITS)){
            b->resultado = I2C_NACK;
        }
        else{
            b->resultado = I2C_ERROR;
        }
        b->terminada = true;
        eventos_publicar(EV_I2C);
    }
}

static void isr_i2c0(void){ isr_bus(&buses[0]); }
static void isr_i2c1(void){ isr_bus(&buses[1]); }

/** Se agotó el plazo (IRQ del pool de alarmas): solo avisa. El dato es el bus. */
static int64_t timeout_cb(alarm_id_t id, void *dato){
    (void)id;
    ((bus_t *)dato)->vencido = true;
    eventos_publicar(EV_I2C);
    return 0;
}

/** Arranca la transaccion guardada en `actual`. Solo con el bus libre. */
static void iniciar(bus_t *b){
    i2c_hw_t *hw = i2c_get_hw(b->inst);
    hw->enable = 0;                 // la direccion destino solo se cambia con el controlador apagado
    hw->tar = b->actual.dir;
    hw->enable = 1;
    (void)hw->clr_intr;

    b->idx_cmd = 0;
    b->rx_rec = 0;
    b->stop_visto = false;
    b->abortada = false;
    b->terminada = false;
    b->vencido = false;

    uint32_t mascara = I2C_IC_INTR_MASK_M_TX_EMPTY_BITS | I2C_IC_INTR_MASK_M_TX_ABRT_BITS | I2C_IC_INTR_MASK_M_STOP_DET_BITS;
    if(b->actual.n_lec != 0){
        mascara |= I2C_IC_INTR_MASK_M_RX_FULL_BITS;
    }
    b->alarma = add_alarm_in_ms(I2C_TIMEOUT_MS, timeout_cb, b, true);
    hw->intr_mask = mascara;
}

static void bus_iniciar(bus_t *b, i2c_inst_t *inst, uint irq, irq_handler_t isr, uint sda, uint scl, uint frec){
    b->inst = inst;
    b->irq = irq;
    buffer_init(&b->cola, b->almacen, sizeof(i2c_trans_t), COLA_CAP);
    b->estado = BUS_LIBRE;
    b->terminada = false;

    i2c_init(inst, frec);
    gpio_set_function(sda, GPIO_FUNC_I2C);
    gpio_set_function(scl, GPIO_FUNC_I2C);

    i2c_get_hw(inst)->intr_mask = 0;
    irq_set_exclusive_handler(irq, isr);
    irq_set_enabled(irq, true);
}

void i2c_irq_init(void){
    bus_iniciar(&buses[0], i2c0, I2C0_IRQ, isr_i2c0, I2C_SDA_PIN,  I2C_SCL_PIN,  I2C_FREC_HZ);
    bus_iniciar(&buses[1], i2c1, I2C1_IRQ, isr_i2c1, I2C1_SDA_PIN, I2C1_SCL_PIN, I2C1_FREC_HZ);
}

bool i2c_irq_encolar(const i2c_trans_t *t){
    if((t->bus >= I2C_BUSES) || (t->n_esc > I2C_ESC_MAX) || ((t->n_esc + t->n_lec) == 0) ||
       ((t->n_lec != 0) && (t->lec == NULL))){
        return false;
    }
    if(!buffer_escribir(&buses[t->bus].cola, t)){
        return false;
    }
    eventos_publicar(EV_I2C);
    return true;
}

/** Un paso de un bus: cierra la transaccion terminada y arranca la siguiente. */
static void paso_bus(bus_t *b){
    i2c_hw_t *hw = i2c_get_hw(b->inst);

    if(b->estado == BUS_OCUPADO){
        if(!b->terminada && b->vencido){
            hw->intr_mask = 0;
            hw->enable = 0;
            if(!b->terminada){
                b->resultado = I2C_ERROR;
                b->terminada = true;
                b->timeouts++;
            }
        }
        if(b->terminada){
            cancel_alarm(b->alarma);
            i2c_fin_t fin = b->actual.fin;
            void *ctx = b->actual.ctx;
            i2c_resultado_t res = b->resultado;
            b->terminada = false;
            b->estado = BUS_LIBRE;
            if(fin != NULL){
                fin(ctx, res);
            }
        }
    }

    if(b->estado == BUS_LIBRE){
        if(buffer_leer(&b->cola, &b->actual)){
            b->estado = BUS_OCUPADO;
            iniciar(b);
        }
    }
}

void i2c_irq_paso(void){
    paso_bus(&buses[0]);
    paso_bus(&buses[1]);
}

bool i2c_irq_inactivo(void){
    return (buses[0].estado == BUS_LIBRE) && (buffer_cantidad(&buses[0].cola) == 0) &&
           (buses[1].estado == BUS_LIBRE) && (buffer_cantidad(&buses[1].cola) == 0);
}

uint32_t i2c_irq_timeouts(void){
    return buses[0].timeouts + buses[1].timeouts;
}

uint32_t i2c_irq_perdidas(void){
    return buffer_perdidos(&buses[0].cola) + buffer_perdidos(&buses[1].cola);
}
