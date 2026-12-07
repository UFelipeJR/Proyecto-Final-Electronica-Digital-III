/**
 * \file    main.c
 * \brief   Pip-Boy: ciclo principal. Las ISR y las alarmas publican eventos; aquí hay un `if` por evento.
 *          No se usan estructuras iterativas aparte del propio ciclo infinito.
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "config.h"
#include "datos.h"
#include "eventos.h"
#include "fisio.h"
#include "spo2.h"
#include "sensores.h"
#include "bateria.h"
#include "caminata/pasos.h"
#include "caminata/marcha.h"
#include "drivers/encoder.h"
#include "drivers/i2c_irq.h"
#include "drivers/bmi160.h"
#include "drivers/ina226.h"
#include "drivers/max30102.h"
#include "drivers/mlx90614.h"
#include "drivers/ds3231.h"
#include "drivers/gsr.h"
#include "drivers/actuadores.h"
#include "drivers/ili9488.h"
#include "interfaz/pantalla.h"
#include "interfaz/menu.h"
#include "interfaz/interfaz.h"

int main(void){
    stdio_init_all();

    encoder_init();
    i2c_irq_init();                 /* I2C0 (GP4/GP5) e I2C1 (GP2/GP3) */
    imu_iniciar();
    ina_iniciar();
    max30102_iniciar();
    ds3231_iniciar();               /* SQW a 1 Hz: marca cada segundo */
    actuadores_iniciar();
    actuadores_poner(ACT_LEDS, true);   /* los LEDs quedan encendidos por ahora */
#if MODO_DEPURACION
    actuadores_pulso(ACT_MOTOR, 400);   /* autoprueba: el motor vibra 0.4 s al encender */
#endif
    gsr_iniciar();
    bateria_init();
    pasos_init();
    marcha_init(to_ms_since_boot(get_absolute_time()));
    fisio_iniciar();
    spo2_iniciar();
    ili9488_iniciar();
    interfaz_iniciar();

    printf("Pip-Boy: listo (no compilado/probado por el asistente)\n");

    while(true){
        if(eventos_atender(EV_LCD_TIMER)){
            ili9488_paso(EV_LCD_TIMER);
            interfaz_paso();
            pantalla_paso();
        }
        if(eventos_atender(EV_PANTALLA_FIN)){
            ili9488_paso(EV_PANTALLA_FIN);
            interfaz_paso();
            pantalla_paso();
        }
        if(eventos_atender(EV_ENCODER_GIRO)){
            int8_t paso;
            if(encoder_procesar(&paso)){
                sensores_giro();
                interfaz_girar(paso);
                if(menu_vibra_habilitado()){
                    actuadores_pulso(ACT_MOTOR, VIBRA_GIRO_MS);
                }
#if MODO_DEPURACION
                printf("ENC paso=%d vibra_habilitada=%d motor=%d\n", (int)paso, (int)menu_vibra_habilitado(), (int)actuadores_encendido(ACT_MOTOR));
#endif
            }
        }
        if(eventos_atender(EV_BOTON_BORDE)){
            if(encoder_boton_procesar(EV_BOTON_BORDE)){
                sensores_pulso();
                interfaz_pulsar();
                if(menu_buzzer_habilitado()){
                    actuadores_pulso(ACT_BUZZER, BUZZER_PULSO_MS);
                }
            }
        }
        if(eventos_atender(EV_BOTON_TIMER)){
            if(encoder_boton_procesar(EV_BOTON_TIMER)){
                sensores_pulso();
                interfaz_pulsar();
                if(menu_buzzer_habilitado()){
                    actuadores_pulso(ACT_BUZZER, BUZZER_PULSO_MS);
                }
            }
        }
        if(eventos_atender(EV_ACT_FIN)){
            actuadores_fin();
        }
        if(eventos_atender(EV_I2C)){
            i2c_irq_paso();
        }
        if(eventos_atender(EV_BATERIA)){
            ina_paso(EV_BATERIA);
        }
        if(eventos_atender(EV_BAT_LISTA)){
            sensores_bateria();
        }
        if(eventos_atender(EV_IMU_DATOS)){
            imu_paso(EV_IMU_DATOS);
        }
        if(eventos_atender(EV_IMU_TIMER)){
            imu_paso(EV_IMU_TIMER);
        }
        if(eventos_atender(EV_IMU_LOTE)){
            sensores_pasos();
        }
        if(eventos_atender(EV_PASOS)){
            sensores_pasos();
        }
        if(eventos_atender(EV_MAX_INT)){
            max30102_paso(EV_MAX_INT);
        }
        if(eventos_atender(EV_MAX_TIMER)){
            max30102_paso(EV_MAX_TIMER);
        }
        if(eventos_atender(EV_MAX_MUESTRA)){
            sensores_max();
        }
        if(eventos_atender(EV_GSR)){
            sensores_gsr();
        }
        if(eventos_atender(EV_TICK_1S)){
            ds3231_paso(EV_TICK_1S);
            mlx_paso(EV_TICK_1S);
            sensores_segundo();
        }
        if(eventos_atender(EV_DATOS)){
            interfaz_datos();
        }
        if(eventos_atender(EV_INACTIVO)){
            interfaz_inactivo();
        }
        if(eventos_atender(EV_CURSOR)){
            interfaz_cursor();
        }
        if(eventos_atender(EV_REPOSO)){
            interfaz_paso();
        }
        if(eventos_atender(EV_PANTALLA)){
            pantalla_paso();
        }
        eventos_esperar();
    }
}
