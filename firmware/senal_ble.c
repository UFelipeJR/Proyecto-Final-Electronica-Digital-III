/**
 * \file    senal_ble.c
 * \brief   LEDs como indicador del estado del Bluetooth (solo el pin STATE del HC-08).
 */
#include "senal_ble.h"
#include "config.h"
#include "eventos.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/time.h"
#include "drivers/actuadores.h"
#include "interfaz/menu.h"
#include "alerta_bat.h"

static bool         bloqueado;                    ///< Bajo consumo: los LEDs quedan apagados para siempre
static ble_estado_t estado = BLE_APAGADO;         ///< Solo lo toca el ciclo principal
static volatile bool titilar_pedido;              ///< El main lo escribe y la alarma lo lee
static volatile bool alarma_viva;                 ///< Hay una alarma de titileo programada

/** ISR de STATE: reconoce el flanco y avisa. No lee el pin ni toca los LEDs. */
static void state_isr(void){
    uint32_t ev = gpio_get_irq_event_mask(BLE_STATE_PIN);
    if(ev == 0){
        return;                                   // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(BLE_STATE_PIN, ev);
    eventos_publicar(EV_BLE_STATE);
}

/** Cada medio periodo avisa al main; se detiene sola cuando ya no hay que titilar. */
static int64_t titilar_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    if(!titilar_pedido){
        alarma_viva = false;
        return 0;
    }
    eventos_publicar(EV_LED_BLE);
    return -(int64_t)LED_BLE_PARPADEO_MS * 1000;
}

void senal_ble_iniciar(void){
    gpio_init(BLE_STATE_PIN);
    gpio_set_dir(BLE_STATE_PIN, GPIO_IN);
    gpio_pull_down(BLE_STATE_PIN);                // sin módulo conectado queda en bajo: se ve como emparejando
    gpio_add_raw_irq_handler_masked(BLE_STATE_MASK, state_isr);
    gpio_set_irq_enabled(BLE_STATE_PIN, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);
    senal_ble_actualizar();
}

void senal_ble_actualizar(void){
    if(bloqueado){
        return;
    }
    ble_estado_t nuevo;
    if(!menu_ble_habilitado()){
        nuevo = BLE_APAGADO;
    }
    else if(gpio_get(BLE_STATE_PIN)){
        nuevo = BLE_EMPAREJADO;
    }
    else{
        nuevo = BLE_EMPAREJANDO;
    }
    if((nuevo == estado) && ((nuevo != BLE_EMPAREJANDO) || alarma_viva)){
        return;
    }
    if((nuevo == BLE_EMPAREJADO) && (estado == BLE_EMPAREJANDO)){
        alerta_lanzar(ALERTA_BLE_CONECTA);
    }
    else if((nuevo == BLE_EMPAREJANDO) && (estado == BLE_EMPAREJADO)){
        alerta_lanzar(ALERTA_BLE_DESCONECTA);
    }
    estado = nuevo;
    titilar_pedido = (nuevo == BLE_EMPAREJANDO);
    actuadores_poner(ACT_LEDS, nuevo != BLE_APAGADO);
    if(titilar_pedido && !alarma_viva){
        alarma_viva = (add_alarm_in_ms(LED_BLE_PARPADEO_MS, titilar_cb, NULL, true) >= 0);
    }
}

void senal_ble_bloquear(void){
    bloqueado = true;
    titilar_pedido = false;                       // la alarma de titileo se detiene sola
    estado = BLE_APAGADO;
    actuadores_poner(ACT_LEDS, false);
}

void senal_ble_reponer(void){
    actuadores_poner(ACT_LEDS, estado != BLE_APAGADO);
}

void senal_ble_paso(void){
    if(alerta_bat_activa()){
        return;                                   // un aviso de batería está usando los LEDs
    }
    if(estado == BLE_EMPAREJANDO){
        actuadores_alternar(ACT_LEDS);
    }
}

ble_estado_t senal_ble_estado(void){
    return estado;
}
