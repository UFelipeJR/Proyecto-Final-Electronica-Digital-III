/**
 * \file    main.c
 * \brief   Ciclo principal de CalCamino: toma los eventos de las ISR y los despacha a cada módulo.
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "config.h"
#include "eventos.h"
#include "drivers/encoder.h"
#include "drivers/i2c_irq.h"
#include "drivers/bmi160.h"
#include "drivers/ina226.h"
#include "drivers/ili9488.h"
#include "interfaz/pantalla.h"
#include "caminata/pasos.h"
#include "caminata/sesion.h"
#include "caminata/marcha.h"
#include "energia.h"
#include "apagado.h"
#include "bateria.h"
#include "potencia.h"
#include "drivers/uart_log.h"

/**
 * Inicializa los módulos y atiende el ciclo principal: toma los eventos, procesa lo pendiente,
 * actualiza la pantalla y duerme en WFI hasta el siguiente evento. Nunca retorna.
 */
int main(void){
    int8_t paso;                 /* es del encoder rotativo (no confundir) */

    stdio_init_all();
    uart_log_init();             /* registro por UART0 con DMA, para las mediciones sin USB */

    encoder_init();
    i2c_irq_init();
    imu_iniciar();               /* arranca la configuración del BMI160 */
    ina_iniciar();               /* configura el INA226 y arma su alarma */
    bateria_init();
    ili9488_iniciar();           /* reset y arranque del display (no bloquea) */
    pantalla_iniciar();          /* deja pendiente dibujar la interfaz */
    
    pasos_init();
    sesion_init();               /* arranca en configuración, con los valores por defecto */
    marcha_init(to_ms_since_boot(get_absolute_time()));
    energia_init(to_ms_since_boot(get_absolute_time()));
    apagado_init();
    potencia_init();

#if MODO_DEPURACION
    printf("CalCamino listo.\n");
#endif

    while(1){
        uint32_t ev = eventos_tomar();
        uint32_t ahora = to_ms_since_boot(get_absolute_time());

        if(ev & EV_ENCODER_GIRO){
            if(encoder_procesar(&paso) && !energia_toque(ahora)){   /* en reposo, el toque solo despierta */
                sesion_giro(paso);       /* en configuración ajusta el valor seleccionado */
            }
        }
        if(ev & (EV_BOTON_BORDE | EV_BOTON_TIMER)){
            if(encoder_boton_procesar(ev) && !energia_toque(ahora) && !apagado_activo()){
                sesion_boton();          /* peso -> estatura -> sesión -> peso */
                pantalla_modo(sesion_estado() == SESION_ACTIVA ? PANTALLA_SESION : PANTALLA_CONFIG);
#if MODO_DEPURACION
                printf("sesion: estado=%d peso=%u kg estatura=%u cm\n", (int)sesion_estado(),
                       (unsigned)sesion_peso(), (unsigned)sesion_estatura());
#endif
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
        if(ev & (EV_IMU_LOTE | EV_PASOS)){
            if(pasos_procesar()){
                marcha_paso(pasos_ultimo_ms());
#if MODO_DEPURACION
                printf("PASO %lu  marcha=%lu  t=%lu ms\n", (unsigned long)pasos_total(), (unsigned long)marcha_total(), (unsigned long)pasos_ultimo_ms());
#endif
            }
        }

        /* Marcha y energía: deciden si se camina, si se entra en reposo o si se despierta */
        ahora = to_ms_since_boot(get_absolute_time());     /* después de procesar: ningún paso queda en el futuro */
        marcha_actualizar(ahora);
        bateria_paso();
        apagado_paso(ahora);
        energia_paso(ahora);
        potencia_paso();

        /* Interfaz: se entregan los valores actuales y se dibuja un campo si el display está libre */
        pantalla_config(sesion_peso(), sesion_estatura(), sesion_estado() == SESION_CFG_ESTATURA ? 1u : 0u);
        pantalla_actualizar(sesion_pasos(), sesion_distancia_m(), sesion_kcal(), bateria_pct());
#if MODO_DEPURACION
        pantalla_voltaje(ina_valida() ? ina_mv() : PANTALLA_MV_DESCONOCIDO);   /* para ver la lectura del INA226 */
        pantalla_corriente(ina_valida() ? ina_ma() : PANTALLA_MA_DESCONOCIDO);
#endif
        if(!energia_en_reposo()){
            pantalla_paso();
        }

        eventos_esperar();
    }
}
