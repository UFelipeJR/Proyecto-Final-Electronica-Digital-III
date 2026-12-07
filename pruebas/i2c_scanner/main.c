#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/structs/sio.h"
#include "eventos.h"
#include "i2c_scan.h"

#define LED_MASK        (1u << PICO_DEFAULT_LED_PIN)
#define REESCANEO_MS    2000u

/* Pide un escaneo nuevo: solo publica el evento. */
static int64_t reescaneo_cb(alarm_id_t id, void *dato) {
    (void)id; (void)dato;
    eventos_publicar(EV_ESCANEO);
    return 0;
}

int main(void) {
    stdio_init_all();
    gpio_init_mask(LED_MASK);
    gpio_set_dir_out_masked(LED_MASK);

    i2c_scan_init();
    eventos_publicar(EV_ESCANEO);          /* primer escaneo */

    while (true) {
        uint32_t ev = eventos_tomar();

        if (ev & (EV_ESCANEO | EV_I2C0 | EV_I2C1 | EV_I2C_PLAZO)) {
            uint8_t bus, dir;
            bool solo_escr;
            if (ev & EV_ESCANEO) {
                printf("\nEscaneo  I2C0 (SDA=GP%u, SCL=GP%u)  e  I2C1 (SDA=GP%u, SCL=GP%u)\n",
                       SCAN_I2C0_SDA, SCAN_I2C0_SCL, SCAN_I2C1_SDA, SCAN_I2C1_SCL);
                /* Nivel de las lineas en reposo: deben estar las cuatro en 1 */
                uint32_t pines = sio_hw->gpio_in;
                printf("Reposo: I2C0 SDA=%u SCL=%u | I2C1 SDA=%u SCL=%u\n",
                       (unsigned)((pines >> SCAN_I2C0_SDA) & 1u), (unsigned)((pines >> SCAN_I2C0_SCL) & 1u),
                       (unsigned)((pines >> SCAN_I2C1_SDA) & 1u), (unsigned)((pines >> SCAN_I2C1_SCL) & 1u));
            }
            bool fin = i2c_scan_paso(ev, &bus, &dir, &solo_escr);
            if (dir) {
                printf("  I2C%u: 0x%02X%s\n", bus, dir, solo_escr ? "  (solo responde a escritura)" : "");
            }
            if (fin) {
                printf("Fin: I2C0 = %u dispositivo(s), I2C1 = %u dispositivo(s)\n",
                       i2c_scan_total(0), i2c_scan_total(1));
                sio_hw->gpio_togl = LED_MASK;                       /* LED: un escaneo completo */
                add_alarm_in_ms(REESCANEO_MS, reescaneo_cb, NULL, true);
            }
        }

        eventos_esperar();                 /* sin trabajo pendiente: WFI */
    }
}
