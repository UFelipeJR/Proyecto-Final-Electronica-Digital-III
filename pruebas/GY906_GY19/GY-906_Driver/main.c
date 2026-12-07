#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "gy906.h"


int main() {

    stdio_init_all();

    // Configuracion del GY906
    gy906_config_t sensor = {

        .i2c = i2c0,
        .pin_sda = 2,
        .pin_scl = 3,
        .frecuencia = 100000,
        .direccion = GY906_DIRECCION

    };

    // Inicializar sensor
    gy906_estado_t estado = gy906_iniciar(&sensor);

    if (estado != GY906_OK) {

        printf("Error al inicializar GY906\n");

        while (1) {
            sleep_ms(1000);
        }
    }

    printf("GY906 iniciado correctamente\n");

    gy906_temperaturas_t temperaturas;

    while (1) {

        estado = gy906_leer_temperaturas(
            &temperaturas
        );

        if (estado == GY906_OK) {

            printf("Temperatura ambiente: %.2f C\n",
                    temperaturas.ambiente);

            printf("Temperatura objeto: %.2f C\n",
                    temperaturas.objeto);

        } else {

            printf("Error de lectura: %d\n", estado);
        }

        printf("--------------------------\n");

        sleep_ms(1000);
    }

    return 0;
}
