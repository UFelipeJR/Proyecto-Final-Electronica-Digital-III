
#include "gy906.h"

// Configuracion interna del sensor
static i2c_inst_t *gy906_i2c;
static uint8_t gy906_direccion;
static bool gy906_inicializado = false;


// Calcula el CRC-8 utilizado por SMBus
static uint8_t gy906_calcular_pec(
    const uint8_t *datos,
    uint8_t longitud
) {
    uint8_t crc = 0;

    for (uint8_t i = 0; i < longitud; i++) {

        crc ^= datos[i];

        for (uint8_t j = 0; j < 8; j++) {

            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}


// Inicializa el sensor
gy906_estado_t gy906_iniciar(
    const gy906_config_t *config
) {

    if (config == NULL ||
        config->i2c == NULL ||
        config->frecuencia == 0 ||
        config->frecuencia > 100000 ||
        config->direccion > 0x7F) {

        return GY906_ERROR_PARAMETRO;
    }

    gy906_i2c = config->i2c;
    gy906_direccion = config->direccion;

    // Configurar pines I2C
    gpio_set_function(config->pin_sda, GPIO_FUNC_I2C);
    gpio_set_function(config->pin_scl, GPIO_FUNC_I2C);

    gpio_pull_up(config->pin_sda);
    gpio_pull_up(config->pin_scl);

    // Inicializar periferico I2C
    i2c_init(gy906_i2c, config->frecuencia);

    // Esperar estabilizacion del sensor
    sleep_ms(250);

    gy906_inicializado = true;

    return GY906_OK;
}


// Lee un registro de 16 bits del sensor
static gy906_estado_t gy906_leer_registro(
    uint8_t registro,
    uint16_t *dato
) {

    if (!gy906_inicializado || dato == NULL) {
        return GY906_ERROR_PARAMETRO;
    }

    uint8_t comando = registro;
    uint8_t respuesta[3];

    // Enviar comando de lectura
    int resultado = i2c_write_blocking(
        gy906_i2c,
        gy906_direccion,
        &comando,
        1,
        true
    );

    if (resultado != 1) {
        return GY906_ERROR_I2C;
    }

    // Leer LSB, MSB y PEC
    resultado = i2c_read_blocking(
        gy906_i2c,
        gy906_direccion,
        respuesta,
        3,
        false
    );

    if (resultado != 3) {
        return GY906_ERROR_I2C;
    }

    // Preparar datos para verificar el PEC
    uint8_t datos_pec[5];

    datos_pec[0] = gy906_direccion << 1;
    datos_pec[1] = comando;
    datos_pec[2] = (gy906_direccion << 1) | 1;
    datos_pec[3] = respuesta[0];
    datos_pec[4] = respuesta[1];

    uint8_t pec_calculado = gy906_calcular_pec(
        datos_pec,
        5
    );

    // Verificar integridad
    if (pec_calculado != respuesta[2]) {
        return GY906_ERROR_PEC;
    }

    // Formar palabra de 16 bits
    *dato = ((uint16_t)respuesta[1] << 8)
          | respuesta[0];

    // Comprobar bandera de error del sensor
    if (*dato & 0x8000) {
        return GY906_ERROR_DATO;
    }

    return GY906_OK;
}


// Convierte el valor digital a grados Celsius
static float gy906_convertir_celsius(uint16_t dato) {

    // Los 15 bits inferiores contienen la temperatura
    return ((dato & 0x7FFF) * 0.02f) - 273.15f;
}


// Lee temperatura ambiente
gy906_estado_t gy906_leer_ambiente(float *temperatura) {

    uint16_t dato;

    if (temperatura == NULL) {
        return GY906_ERROR_PARAMETRO;
    }

    gy906_estado_t estado = gy906_leer_registro(
        GY906_REG_TA,
        &dato
    );

    if (estado != GY906_OK) {
        return estado;
    }

    *temperatura = gy906_convertir_celsius(dato);

    return GY906_OK;
}


// Lee temperatura del objeto
gy906_estado_t gy906_leer_objeto(float *temperatura) {

    uint16_t dato;

    if (temperatura == NULL) {
        return GY906_ERROR_PARAMETRO;
    }

    gy906_estado_t estado = gy906_leer_registro(
        GY906_REG_TOBJ1,
        &dato
    );

    if (estado != GY906_OK) {
        return estado;
    }

    *temperatura = gy906_convertir_celsius(dato);

    return GY906_OK;
}


// Lee ambas temperaturas
gy906_estado_t gy906_leer_temperaturas(
    gy906_temperaturas_t *temperaturas
) {

    if (temperaturas == NULL) {
        return GY906_ERROR_PARAMETRO;
    }

    gy906_estado_t estado;

    estado = gy906_leer_ambiente(
        &temperaturas->ambiente
    );

    if (estado != GY906_OK) {
        return estado;
    }

    estado = gy906_leer_objeto(
        &temperaturas->objeto
    );

    return estado;
}
