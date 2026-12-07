/**
 * \file    main.c
 * \brief   Prueba "panel de sensores": muestra en la TFT cada dispositivo (estado + valor) y el encoder.
 *          Polling + IRQ: las ISR solo publican eventos; aqui se atiende una unidad de trabajo por evento.
 *          El unico bucle es el while(true) del ciclo principal.
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "config.h"
#include "eventos.h"
#include "drivers/encoder.h"
#include "drivers/i2c_irq.h"
#include "drivers/bmi160.h"
#include "drivers/ina226.h"
#include "drivers/max30102.h"
#include "drivers/mlx90614.h"
#include "drivers/ds3231.h"
#include "drivers/gsr.h"
#include "drivers/hc08.h"
#include "drivers/actuadores.h"
#include "drivers/ili9488.h"
#include "panel.h"

int main(void){
    int8_t paso;
    uint32_t rojo, ir;
    imu_lote_t lote;

    stdio_init_all();

    encoder_init();
    i2c_irq_init();              /* I2C0 (GP4/GP5) e I2C1 (GP2/GP3) */
    imu_iniciar();
    ina_iniciar();
    max30102_iniciar();
    actuadores_iniciar();        /* LEDs, buzzer y motor apagados */
    gsr_iniciar();               /* SPI1 + alarma de 60 Hz */
    hc08_iniciar();              /* UART1 + pin STATE */
    ili9488_iniciar();
    panel_iniciar();             /* alarmas de 1 s y de refresco */

    printf("Panel de sensores listo (no compilado/probado por el asistente).\n");

    while(true){
        uint32_t ev = eventos_tomar();

        if(ev & EV_ENCODER_GIRO){
            if(encoder_procesar(&paso)){
                panel_encoder_paso(paso);
                printf("ENC %s\n", (paso > 0) ? "CW" : "CCW");
            }
        }
        if(ev & (EV_BOTON_BORDE | EV_BOTON_TIMER)){
            if(encoder_boton_procesar(ev)){
                panel_encoder_pulso();
                printf("ENC PULSADOR\n");
            }
        }
        if(ev & EV_BATERIA){
            ina_paso(ev);
        }
        if(ev & (EV_PANTALLA_FIN | EV_LCD_TIMER)){
            ili9488_paso(ev);
        }
        if(ev & EV_I2C){
            i2c_irq_paso();
        }
        if(ev & (EV_IMU_TIMER | EV_IMU_DATOS)){
            imu_paso(ev);
        }
        if(ev & EV_IMU_LOTE){
            if(imu_lote_leer(&lote)){
                panel_imu(&lote.m[IMU_FRAMES_WM - 1u]);
            }
        }
        if(ev & (EV_MAX_INT | EV_MAX_TIMER)){
            max30102_paso(ev);
        }
        if(ev & EV_MAX_MUESTRA){
            if(max30102_muestra(&rojo, &ir)){
                panel_max(rojo, ir);
            }
        }
        if(ev & EV_GSR){
            gsr_paso();
        }
        if(ev & (EV_BLE_RX | EV_BLE_STATE | EV_TICK_1S)){
            hc08_paso(ev);
        }
        if(ev & EV_TICK_1S){
            printf("GSR valido=%d crudo=%u filtrado=%u mv=%lu sobrescritas=%lu fallos=%lu\n",
                   (int)gsr_valido(), (unsigned)gsr_crudo(), (unsigned)gsr_filtrado(), (unsigned long)gsr_mv(),
                   (unsigned long)gsr_sobrescritas(), (unsigned long)gsr_fallos());
            printf("HC08 STATE=%d presente=%d rx=%lu tx=%lu err=%lu (fe=%lu be=%lu pe=%lu oe=%lu) recientes=\"%s\"\n",
                   (int)hc08_conectado(), (int)hc08_presente(), (unsigned long)hc08_rx_bytes(),
                   (unsigned long)hc08_tx_mensajes(), (unsigned long)hc08_errores(),
                   (unsigned long)hc08_err_fe(), (unsigned long)hc08_err_be(),
                   (unsigned long)hc08_err_pe(), (unsigned long)hc08_err_oe(), hc08_recientes());
        }
        if(ev & EV_TICK_1S){
            mlx_paso(ev);
            ds3231_paso(ev);
        }

        panel_paso();            /* dibuja un texto si el display esta libre */
        eventos_esperar();
    }
}
