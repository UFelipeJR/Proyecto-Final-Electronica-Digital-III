/* Prueba del interruptor de la luz de fondo: el nivel de GP22 se elige por el puerto serie.
   Con el PNP en el lado alto: GP22 en BAJO (0 V) enciende la luz, en ALTO (3,3 V) la apaga.
   Comandos: 1 = GP22 en alto (3,3 V)   0 = GP22 en bajo (0 V)   t = cambiar   ? = estado */
#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/structs/sio.h"
#include "eventos.h"

#define BL_PIN    22u
#define BL_MASK   (1u << BL_PIN)
#define LED_MASK  (1u << PICO_DEFAULT_LED_PIN)

/* Llamada por el SDK desde su interrupcion cuando llegan caracteres: solo avisa */
static void serie_cb(void *dato) {
    (void)dato;
    eventos_publicar(EV_SERIAL);
}

static void mostrar_estado(void) {
    bool alto = (sio_hw->gpio_out & BL_MASK) != 0;
    printf("GP22 = %s\n", alto ? "3,3 V (luz apagada)" : "0 V (luz encendida)");
}

static void poner_nivel(bool alto) {
    if (alto) {
        sio_hw->gpio_set = BL_MASK;
        sio_hw->gpio_clr = LED_MASK;                 /* LED de la placa: apagado = GP22 alto */
    } else {
        sio_hw->gpio_clr = BL_MASK;
        sio_hw->gpio_set = LED_MASK;                 /* LED de la placa: encendido = GP22 bajo */
    }
    mostrar_estado();
}

int main(void) {
    stdio_init_all();
    gpio_init_mask(BL_MASK | LED_MASK);
    gpio_set_dir_out_masked(BL_MASK | LED_MASK);
    sio_hw->gpio_set = BL_MASK;                      /* arranca en 3,3 V: luz apagada */

    stdio_set_chars_available_callback(serie_cb, NULL);

    printf("\nPrueba GP22 (luz de fondo). Comandos: 1 = alto 3,3 V | 0 = bajo 0 V | t = cambiar | ? = estado\n");
    mostrar_estado();

    while (true) {
        uint32_t ev = eventos_tomar();

        if (ev & EV_SERIAL) {
            int c = getchar_timeout_us(0);           /* lee lo que ya llego, sin esperar */
            if (c != PICO_ERROR_TIMEOUT) {           /* un caracter por vuelta */
                if (c == '1')      poner_nivel(true);
                else if (c == '0') poner_nivel(false);
                else if (c == 't') poner_nivel((sio_hw->gpio_out & BL_MASK) == 0);
                else if (c == '?') mostrar_estado();
                else if (c != '\r' && c != '\n') printf("Comando desconocido: usa 1, 0, t o ?\n");
                eventos_publicar(EV_SERIAL);         /* puede haber mas caracteres */
            }
        }

        eventos_esperar();                           /* sin trabajo pendiente: WFI */
    }
}
