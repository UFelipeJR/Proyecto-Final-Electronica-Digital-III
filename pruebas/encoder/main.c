#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/structs/sio.h"
#include "eventos.h"
#include "encoder.h"

#define LED_MASK  (1u << PICO_DEFAULT_LED_PIN)

int main(void) {
    stdio_init_all();
    gpio_init_mask(LED_MASK);
    gpio_set_dir_out_masked(LED_MASK);

    enc_init();

    int32_t  posicion = 0;          /* clics acumulados (CW suma, CCW resta) */
    uint32_t perdidos_vistos = 0;

    while (true) {
        uint32_t ev = eventos_tomar();

        if (ev & EV_ENC) {
            enc_event_t e;
            if (enc_pop(&e)) {                         /* un evento por vuelta */
                uint32_t latencia_us = time_us_32() - e.t_us;

                if (e.type == ENC_EVT_CW)  posicion++;
                if (e.type == ENC_EVT_CCW) posicion--;

                const char *nombre = (e.type == ENC_EVT_CW)  ? "CW      " :
                                     (e.type == ENC_EVT_CCW) ? "CCW     " : "PULSADOR";
                printf("%s  posicion=%ld  atencion=%lu us\n",
                       nombre, (long)posicion, (unsigned long)latencia_us);

                sio_hw->gpio_togl = LED_MASK;          /* LED: llego un evento */

                if (enc_hay_eventos()) {               /* quedan mas: volver luego */
                    eventos_publicar(EV_ENC);
                }
            }
            if (enc_dropped() != perdidos_vistos) {
                perdidos_vistos = enc_dropped();
                printf("PERDIDOS: %lu\n", (unsigned long)perdidos_vistos);
            }
        }

        eventos_esperar();          /* sin trabajo pendiente: WFI */
    }
}
