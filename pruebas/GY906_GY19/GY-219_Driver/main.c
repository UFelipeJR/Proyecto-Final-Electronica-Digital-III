
#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"

#include "gy219.h"

// Crear instancia del sensor
GY219 sensor;

// Estructura de mediciones
GY219_Data mediciones;

int main()
{
    stdio_init_all();

    sleep_ms(2000);

    printf("Monitor de bateria GY-219\n");

    // Inicializar sensor
    bool estado = GY219_Init(
        &sensor,
        i2c0,
        GY219_ADDRESS,
        4,          // SDA: GP4
        5,          // SCL: GP5
        0.1f,       // Resistencia shunt: 0.1 ohm
        3.2f        // Corriente maxima configurada: 3.2 A
    );

    if (!estado)
    {
        printf("Error: sensor no encontrado o configuracion incorrecta\n");

        while (1)
            sleep_ms(1000);
    }

    printf("Sensor inicializado correctamente\n");

    while (1)
    {
        if (GY219_Read(&sensor, &mediciones))
        {
            printf("\n-------------------------\n");

            printf("Voltaje bateria: %.3f V\n",
                    mediciones.voltage_V);

            printf("Corriente: %.3f mA\n",
                    mediciones.current_mA);

            printf("Potencia: %.3f mW\n",
                    mediciones.power_mW);

            printf("Voltaje shunt: %.3f mV\n",
                    mediciones.shunt_voltage_mV);

        }
        else
        {
            printf("Error leyendo el sensor\n");
        }

        sleep_ms(500);
    }
}
