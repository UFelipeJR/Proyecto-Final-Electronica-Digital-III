
#ifndef GY219_H
#define GY219_H

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include <stdbool.h>
#include <stdint.h>

// Direccion I2C del INA219
#define GY219_ADDRESS       0x40

// Registros del INA219
#define GY219_REG_CONFIG    0x00
#define GY219_REG_SHUNT     0x01
#define GY219_REG_BUS       0x02
#define GY219_REG_POWER     0x03
#define GY219_REG_CURRENT   0x04
#define GY219_REG_CALIB     0x05

// Configuracion I2C
#define GY219_I2C_FREQ      100000

// Estructura de mediciones
typedef struct
{
    float voltage_V;
    float shunt_voltage_mV;
    float current_mA;
    float power_mW;

} GY219_Data;

// Estructura del sensor
typedef struct
{
    i2c_inst_t *i2c;
    uint8_t address;

    float shunt_ohms;
    float current_lsb;

    uint16_t calibration;

} GY219;

// Inicializacion
bool GY219_Init(
    GY219 *sensor,
    i2c_inst_t *i2c,
    uint8_t address,
    uint sda_pin,
    uint scl_pin,
    float shunt_ohms,
    float max_current_A
);

// Comprobar conexion
bool GY219_IsConnected(GY219 *sensor);

// Leer un registro
bool GY219_ReadRegister(
    GY219 *sensor,
    uint8_t reg,
    uint16_t *value
);

// Escribir un registro
bool GY219_WriteRegister(
    GY219 *sensor,
    uint8_t reg,
    uint16_t value
);

// Lectura completa
bool GY219_Read(GY219 *sensor, GY219_Data *data);

// Lecturas individuales
bool GY219_ReadVoltage(GY219 *sensor, float *voltage);
bool GY219_ReadCurrent(GY219 *sensor, float *current);
bool GY219_ReadPower(GY219 *sensor, float *power);

#endif
