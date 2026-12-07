/**
 * \file    encoder.c
 * \brief   Implementación del driver del encoder KY-040.
 */
#include "encoder.h"
#include "config.h"
#include "eventos.h"
#include "caminata/buffer.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"
#include "hardware/timer.h"

_Static_assert(ENC_DT_PIN == ENC_CLK_PIN + 1u, "DT debe ser el GPIO siguiente a CLK");

/// Cambio de posición según (estado_anterior << 2) | estado_nuevo. Estado = (DT << 1) | CLK.
static const int8_t tabla_giro[16] = {
     0, +1, -1,  0,
    -1,  0,  0, +1,
    +1,  0,  0, -1,
     0, -1, +1,  0
};

static uint8_t almacen_estados[32];   ///< Muestras capturadas por la ISR
static buffer_t cola_estados;
static uint8_t estado_ant;            ///< Solo lo usa el ciclo principal
static int8_t acumulado;              ///< Solo lo usa el ciclo principal

/* ---------------- Pulsador ---------------- */
typedef enum {
    BTN_LIBRE,              ///< Suelto y estable, espera un flanco
    BTN_CONFIRMA_PRESION,   ///< Hubo un flanco: espera que pase el rebote para confirmar la pulsación
    BTN_PRESIONADO,         ///< Pulsado y estable, espera un flanco
    BTN_CONFIRMA_SUELTA     ///< Hubo un flanco: espera que pase el rebote para confirmar que se soltó
} estado_boton_t;

static estado_boton_t estado_boton;   ///< Solo lo usa el ciclo principal
static uint alarma_boton;             ///< Número del alarm de hardware reservado

/** ISR del pulsador: reconoce, se desactiva y avisa. */
static void boton_irq(void){
    uint32_t ev = gpio_get_irq_event_mask(ENC_SW_PIN);
    if(ev == 0){
        return;                                 // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(ENC_SW_PIN, ev);
    gpio_set_irq_enabled(ENC_SW_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, false);   // ignora los rebotes
    eventos_publicar(EV_BOTON_BORDE);
}

/** Callback del alarm (contexto de interrupción): solo avisa que venció el tiempo. */
static void boton_alarma_cb(uint num){
    (void)num;
    eventos_publicar(EV_BOTON_TIMER);
}

/** ISR: captura el estado de los pines y avisa. No decodifica nada. */
static void encoder_irq(void){
    uint32_t ev_clk = gpio_get_irq_event_mask(ENC_CLK_PIN);
    uint32_t ev_dt  = gpio_get_irq_event_mask(ENC_DT_PIN);
    if((ev_clk | ev_dt) == 0){
        return;                                 // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(ENC_CLK_PIN, ev_clk);  // primero se reconoce...
    gpio_acknowledge_irq(ENC_DT_PIN, ev_dt);

    uint8_t estado = (uint8_t)((gpio_get_all() >> ENC_CLK_PIN) & 0x3u);   // ...y después se lee
    buffer_escribir(&cola_estados, &estado);
    eventos_publicar(EV_ENCODER_GIRO);
}

void encoder_init(void){
    buffer_init(&cola_estados, almacen_estados, sizeof(uint8_t), 32);

    gpio_init_mask(ENC_MASK_ROT);               // pines como GPIO de entrada
    estado_ant = (uint8_t)((gpio_get_all() >> ENC_CLK_PIN) & 0x3u);
    acumulado = 0;

    gpio_add_raw_irq_handler_masked(ENC_MASK_ROT, encoder_irq);
    gpio_set_irq_enabled(ENC_CLK_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(ENC_DT_PIN,  GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);

    /* Pulsador */
    gpio_init_mask(ENC_MASK_SW);
    estado_boton = ((gpio_get_all() & ENC_MASK_SW) == 0) ? BTN_PRESIONADO : BTN_LIBRE;   // si arranca pulsado, no reporta
    alarma_boton = (uint)hardware_alarm_claim_unused(true);
    hardware_alarm_set_callback(alarma_boton, boton_alarma_cb);
    gpio_add_raw_irq_handler_masked(ENC_MASK_SW, boton_irq);
    gpio_set_irq_enabled(ENC_SW_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
}

bool encoder_procesar(int8_t *paso){
    uint8_t nuevo;
    if(!buffer_leer(&cola_estados, &nuevo)){
        return false;                           // no había muestras
    }
    if(buffer_cantidad(&cola_estados) != 0){
        eventos_publicar(EV_ENCODER_GIRO);      // quedan más: volver en la próxima vuelta
    }

    acumulado += tabla_giro[(estado_ant << 2) | nuevo];
    estado_ant = nuevo;

    if(acumulado >= ENC_TRANSICIONES_POR_CLIC){
        acumulado = 0;
        *paso = ENC_SENTIDO;
        return true;
    }
    if(acumulado <= -ENC_TRANSICIONES_POR_CLIC){
        acumulado = 0;
        *paso = -ENC_SENTIDO;
        return true;
    }
    return false;
}

uint32_t encoder_perdidos(void){
    return buffer_perdidos(&cola_estados);
}

/** Reactiva la interrupción del pulsador y detecta cambios ocurridos mientras estaba ignorada. */
static void boton_rehabilitar(bool pulsado_esperado){
    gpio_set_irq_enabled(ENC_SW_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    bool pulsado_real = ((gpio_get_all() & ENC_MASK_SW) == 0);
    if(pulsado_real != pulsado_esperado){
        eventos_publicar(EV_BOTON_BORDE);       // el botón cambió mientras se ignoraba
    }
}

bool encoder_boton_procesar(uint32_t ev){
    bool pulsacion = false;

    if(ev & EV_BOTON_BORDE){
        if(estado_boton == BTN_LIBRE){
            estado_boton = BTN_CONFIRMA_PRESION;
            hardware_alarm_set_target(alarma_boton, delayed_by_ms(get_absolute_time(), ENC_REBOTE_MS));
        }
        else if(estado_boton == BTN_PRESIONADO){
            estado_boton = BTN_CONFIRMA_SUELTA;
            hardware_alarm_set_target(alarma_boton, delayed_by_ms(get_absolute_time(), ENC_REBOTE_MS));
        }
    }

    if(ev & EV_BOTON_TIMER){
        bool pulsado = ((gpio_get_all() & ENC_MASK_SW) == 0);   // activo en bajo
        switch(estado_boton){
        case BTN_CONFIRMA_PRESION:
            if(pulsado){
                estado_boton = BTN_PRESIONADO;
                pulsacion = true;               // pulsación confirmada
            }
            else{
                estado_boton = BTN_LIBRE;       // era ruido
            }
            boton_rehabilitar(estado_boton == BTN_PRESIONADO);
            break;
        case BTN_CONFIRMA_SUELTA:
            estado_boton = pulsado ? BTN_PRESIONADO : BTN_LIBRE;
            boton_rehabilitar(estado_boton == BTN_PRESIONADO);
            break;
        default:
            break;                              // evento fuera de lugar: se ignora
        }
    }
    return pulsacion;
}