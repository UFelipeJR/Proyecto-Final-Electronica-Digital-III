#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/structs/sio.h"
#include "eventos.h"
#include "i2c_irq.h"
#include "max30102.h"

#define LED_MASK       (1u << PICO_DEFAULT_LED_PIN)
#define UMBRAL_DEDO    50000u     /* IR por encima de esto: hay un dedo */
#define IMPRIMIR_CADA  10u        /* una de cada N muestras (100 sps -> 10 lineas/s) */

static const char *const nombre_estado[] = {
    "APAGADO", "ID", "RESET", "ESPERA", "CONFIG", "LIMPIA", "LISTO", "FALLO"
};

int main(void) {
    stdio_init_all();
    gpio_init_mask(LED_MASK);
    gpio_set_dir_out_masked(LED_MASK);

    i2c_irq_init();
    max30102_iniciar();

    max_estado_t estado_visto = MAX_APAGADO;
    uint32_t cuenta = 0;

    while (true) {
        uint32_t ev = eventos_tomar();

        if (ev & (EV_I2C0 | EV_I2C_PLAZO)) {
            i2c_irq_paso(ev);
        }
        if (ev & (EV_MAX_INT | EV_MAX_TIMER)) {
            max30102_paso(ev);
        }
        if (ev & EV_MAX_MUESTRA) {
            uint32_t red, ir;
            if (max30102_muestra(&red, &ir)) {
                cuenta++;
                if ((cuenta % IMPRIMIR_CADA) == 0) {
                    printf("RED=%6lu  IR=%6lu  %s  lotes=%lu perdidas=%lu errores=%lu INT=%u\n",
                           (unsigned long)red, (unsigned long)ir,
                           ir >= UMBRAL_DEDO ? "DEDO   " : "sin dedo",
                           (unsigned long)max30102_lotes(),
                           (unsigned long)max30102_fifo_perdidas(),
                           (unsigned long)(max30102_errores() + i2c_irq_timeouts()),
                           max30102_int_activo() ? 0u : 1u);
                    sio_hw->gpio_togl = LED_MASK;      /* LED: llegan muestras */
                }
            }
        }

        if (max30102_estado() != estado_visto) {       /* avisa cada cambio de estado */
            estado_visto = max30102_estado();
            printf("MAX30102: %s (PART_ID=0x%02X)\n",
                   nombre_estado[estado_visto], max30102_part_id());
        }

        eventos_esperar();                 /* sin trabajo pendiente: WFI */
    }
}
