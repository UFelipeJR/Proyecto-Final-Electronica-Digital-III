/**
 * \file    actuadores.c
 * \brief   Encendido y apagado de los tres actuadores. El apagado del PWM se hace con nivel 0
 *          (la salida queda en bajo), no deteniendo el contador, que podria dejarla en alto.
 */
#include "actuadores.h"
#include "config.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"

static bool     estado[ACT_N];
static uint32_t wrap_buz, wrap_mot;      ///< cuenta maxima de cada PWM

/** Deja el PWM del pin corriendo con nivel 0 (salida en bajo). Devuelve el wrap usado. */
static uint32_t pwm_preparar(uint pin, uint32_t hz){
    gpio_set_function(pin, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(pin);
    uint32_t wrap = (clock_get_hz(clk_sys) / hz) - 1u;       // 2 kHz -> 62499, 25 kHz -> 4999 (caben en 16 bits)
    pwm_set_wrap(slice, (uint16_t)wrap);
    pwm_set_chan_level(slice, pwm_gpio_to_channel(pin), 0);
    pwm_set_enabled(slice, true);
    return wrap;
}

static void pwm_nivel(uint pin, uint32_t wrap, uint32_t duty_pct){
    pwm_set_chan_level(pwm_gpio_to_slice_num(pin), pwm_gpio_to_channel(pin),
                       (uint16_t)(((wrap + 1u) * duty_pct) / 100u));
}

void actuadores_iniciar(void){
    gpio_init(ACT_LED_PIN);
    gpio_set_dir(ACT_LED_PIN, GPIO_OUT);
    gpio_put(ACT_LED_PIN, 0);

#if BUZZER_ACTIVO
    gpio_init(ACT_BUZ_PIN);
    gpio_set_dir(ACT_BUZ_PIN, GPIO_OUT);
    gpio_put(ACT_BUZ_PIN, 0);
#else
    wrap_buz = pwm_preparar(ACT_BUZ_PIN, BUZZER_TONO_HZ);
#endif
    wrap_mot = pwm_preparar(ACT_MOT_PIN, MOTOR_PWM_HZ);

    estado[ACT_LEDS] = false;
    estado[ACT_BUZZER] = false;
    estado[ACT_MOTOR] = false;
}

void actuadores_poner(actuador_t a, bool encendido){
    if(a >= ACT_N){
        return;
    }
    estado[a] = encendido;
    switch(a){
    case ACT_LEDS:
        gpio_put(ACT_LED_PIN, encendido);
        break;
    case ACT_BUZZER:
#if BUZZER_ACTIVO
        gpio_put(ACT_BUZ_PIN, encendido);
#else
        pwm_nivel(ACT_BUZ_PIN, wrap_buz, encendido ? 50u : 0u);     // tono con 50 % de ciclo
#endif
        break;
    default:   /* ACT_MOTOR */
        pwm_nivel(ACT_MOT_PIN, wrap_mot, encendido ? MOTOR_DUTY_PCT : 0u);
        break;
    }
}

void actuadores_alternar(actuador_t a){
    if(a < ACT_N){
        actuadores_poner(a, !estado[a]);
    }
}

bool actuadores_encendido(actuador_t a){
    return (a < ACT_N) ? estado[a] : false;
}
