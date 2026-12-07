#include "gy219.h"

// -----------------------------------------
// ESCRIBIR REGISTRO
// -----------------------------------------
bool GY219_WriteRegister(GY219 *sensor,
                         uint8_t reg,
                         uint16_t value)
{
    uint8_t buffer[3];

    buffer[0] = reg;
    buffer[1] = (value >> 8) & 0xFF;
    buffer[2] = value & 0xFF;

    int resultado = i2c_write_timeout_us(
        sensor->i2c,
        sensor->address,
        buffer,
        3,
        false,
        100000
    );

    return resultado == 3;
}

// -----------------------------------------
// LEER REGISTRO
// -----------------------------------------
bool GY219_ReadRegister(GY219 *sensor,
                        uint8_t reg,
                        uint16_t *value)
{
    uint8_t buffer[2];

    int resultado = i2c_write_timeout_us(
        sensor->i2c,
        sensor->address,
        &reg,
        1,
        true,
        100000
    );

    if (resultado != 1)
        return false;

    resultado = i2c_read_timeout_us(
        sensor->i2c,
        sensor->address,
        buffer,
        2,
        false,
        100000
    );

    if (resultado != 2)
        return false;

    *value = ((uint16_t)buffer[0] << 8) | buffer[1];

    return true;
}

// -----------------------------------------
// COMPROBAR CONEXION
// -----------------------------------------
bool GY219_IsConnected(GY219 *sensor)
{
    uint16_t valor;

    return GY219_ReadRegister(
        sensor,
        GY219_REG_CONFIG,
        &valor
    );
}

// -----------------------------------------
// INICIALIZAR SENSOR
// -----------------------------------------
bool GY219_Init(GY219 *sensor,
                i2c_inst_t *i2c,
                uint8_t address,
                uint sda_pin,
                uint scl_pin,
                float shunt_ohms,
                float max_current_A)
{
    if (sensor == NULL ||
        i2c == NULL ||
        shunt_ohms <= 0 ||
        max_current_A <= 0)
        return false;

    sensor->i2c = i2c;
    sensor->address = address;
    sensor->shunt_ohms = shunt_ohms;

    // Configurar I2C
    i2c_init(i2c, GY219_I2C_FREQ);

    gpio_set_function(sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(scl_pin, GPIO_FUNC_I2C);

    gpio_pull_up(sda_pin);
    gpio_pull_up(scl_pin);

    // Verificar sensor
    if (!GY219_IsConnected(sensor))
        return false;

    // Calcular resolucion de corriente
    sensor->current_lsb = max_current_A / 32768.0f;

    // Calcular calibracion
    float calibracion =
        0.04096f /
        (sensor->current_lsb * shunt_ohms);

    sensor->calibration = (uint16_t)calibracion;

    if (sensor->calibration == 0)
        return false;

    // Configuracion:
    // Bus: 32V
    // Shunt: 320mV
    // ADC: 12 bits
    // Modo: continuo (voltaje y corriente)

    if (!GY219_WriteRegister(
        sensor,
        GY219_REG_CONFIG,
        0x399F))
        return false;

    // Configurar calibracion
    if (!GY219_WriteRegister(
        sensor,
        GY219_REG_CALIB,
        sensor->calibration))
        return false;

    return true;
}

// -----------------------------------------
// LEER TODAS LAS MEDICIONES
// -----------------------------------------
bool GY219_Read(GY219 *sensor, GY219_Data *data)
{
    uint16_t bus_raw;
    uint16_t shunt_raw;
    uint16_t current_raw;
    uint16_t power_raw;

    if (sensor == NULL || data == NULL)
        return false;

    // Leer registros
    if (!GY219_ReadRegister(sensor, GY219_REG_BUS, &bus_raw))
        return false;

    if (!GY219_ReadRegister(sensor, GY219_REG_SHUNT, &shunt_raw))
        return false;

    if (!GY219_ReadRegister(sensor, GY219_REG_CURRENT, &current_raw))
        return false;

    if (!GY219_ReadRegister(sensor, GY219_REG_POWER, &power_raw))
        return false;

    // Comprobar desbordamiento del ADC
    if (bus_raw & 0x0001)
        return false;

    // Convertir voltaje del bus
    float bus_voltage = (bus_raw >> 3) * 0.004f;

    // Convertir voltaje shunt
    int16_t shunt_signed = (int16_t)shunt_raw;

    data->shunt_voltage_mV =
        shunt_signed * 0.01f;

    // Voltaje en el lado de la bateria (VIN+)
    data->voltage_V =
        bus_voltage + data->shunt_voltage_mV / 1000.0f;

    // Convertir corriente
    int16_t current_signed = (int16_t)current_raw;

    data->current_mA =
        current_signed * sensor->current_lsb * 1000.0f;

    // Convertir potencia
    data->power_mW =
        power_raw * sensor->current_lsb * 20.0f * 1000.0f;

    return true;
}

// -----------------------------------------
// LECTURA INDIVIDUAL DE VOLTAJE
// -----------------------------------------
bool GY219_ReadVoltage(GY219 *sensor, float *voltage)
{
    GY219_Data data;

    if (voltage == NULL)
        return false;

    if (!GY219_Read(sensor, &data))
        return false;

    *voltage = data.voltage_V;

    return true;
}

// -----------------------------------------
// LECTURA INDIVIDUAL DE CORRIENTE
// -----------------------------------------
bool GY219_ReadCurrent(GY219 *sensor, float *current)
{
    GY219_Data data;

    if (current == NULL)
        return false;

    if (!GY219_Read(sensor, &data))
        return false;

    *current = data.current_mA;

    return true;
}

// -----------------------------------------
// LECTURA INDIVIDUAL DE POTENCIA
// -----------------------------------------
bool GY219_ReadPower(GY219 *sensor, float *power)
{
    GY219_Data data;

    if (power == NULL)
        return false;

    if (!GY219_Read(sensor, &data))
        return false;

    *power = data.power_mW;

    return true;
}
