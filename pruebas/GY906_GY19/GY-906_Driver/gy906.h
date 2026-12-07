
#ifndef GY906_H
#define GY906_H

#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Dirección I2C del sensor
#define GY906_DIRECCION  0x5A

// Registros de temperatura
#define GY906_REG_TA     0x06
#define GY906_REG_TOBJ1  0x07

// Códigos de error
typedef enum {
    GY906_OK = 0,
    GY906_ERROR_I2C = -1,
    GY906_ERROR_DATO = -2,
    GY906_ERROR_PARAMETRO = -3,
    GY906_ERROR_PEC = -4
} gy906_estado_t;

// Estructura de configuración
typedef struct {
    i2c_inst_t *i2c;
    uint pin_sda;
    uint pin_scl;
    uint32_t frecuencia;
    uint8_t direccion;
} gy906_config_t;

// Estructura para almacenar temperaturas
typedef struct {
    float ambiente;
    float objeto;
} gy906_temperaturas_t;

// Inicializar el sensor
gy906_estado_t gy906_iniciar(
    const gy906_config_t *config
);

// Leer temperatura ambiente
gy906_estado_t gy906_leer_ambiente(float *temperatura);

// Leer temperatura del objeto
gy906_estado_t gy906_leer_objeto(float *temperatura);

// Leer ambas temperaturas
gy906_estado_t gy906_leer_temperaturas(
    gy906_temperaturas_t *temperaturas
);

#endif
