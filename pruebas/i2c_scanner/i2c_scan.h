#ifndef I2C_SCAN_H
#define I2C_SCAN_H

#include <stdbool.h>
#include <stdint.h>

#define SCAN_BUSES      2u
/* I2C0 (rapido): GP4 SDA / GP5 SCL, 400 kHz
   I2C1 (lento):  GP2 SDA / GP3 SCL, 100 kHz (el MLX90614 no pasa de 100 kHz) */
#define SCAN_I2C0_SDA   4u
#define SCAN_I2C0_SCL   5u
#define SCAN_I2C0_HZ    400000u
#define SCAN_I2C1_SDA   2u
#define SCAN_I2C1_SCL   3u
#define SCAN_I2C1_HZ    100000u

#define SCAN_DIR_MIN    0x08u   /* 0x00-0x07 estan reservadas */
#define SCAN_DIR_MAX    0x77u   /* 0x78-0x7F estan reservadas */
#define SCAN_PLAZO_MS   5u      /* plazo maximo de un sondeo */

/* Configura los dos buses y sus interrupciones. Se llama antes del ciclo principal. */
void i2c_scan_init(void);

/* Avanza el escaneo un paso (primero I2C0, luego I2C1). Se llama con los eventos tomados.
   *bus y *encontrada: direccion que respondio en este paso (encontrada = 0 si ninguna).
   *solo_escritura: true si la direccion no contesto a la lectura pero si a la escritura.
   Devuelve true cuando terminaron los dos buses. */
bool i2c_scan_paso(uint32_t ev, uint8_t *bus, uint8_t *encontrada, bool *solo_escritura);

/* Dispositivos encontrados en el ultimo escaneo de un bus (0 o 1). */
uint8_t i2c_scan_total(uint8_t bus);

#endif /* I2C_SCAN_H */
