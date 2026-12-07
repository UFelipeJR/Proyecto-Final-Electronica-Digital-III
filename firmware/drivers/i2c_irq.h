/**
 * \file    i2c_irq.h
 * \brief   Bus I2C0 por interrupciones, con cola de transacciones (polling + IRQs).
 * \details Los drivers de dispositivos piden transacciones con i2c_irq_encolar().
 *          La ISR mueve los bytes entre la transacción y la FIFO del hardware.
 *          El ciclo principal arranca cada transacción y, al terminar, llama a la
 *          función de fin que dejó el solicitante.
 */
#ifndef I2C_IRQ_H
#define I2C_IRQ_H

#include <stdint.h>
#include <stdbool.h>

#define I2C_BUSES     2     ///< Buses manejados: 0 = I2C0, 1 = I2C1
#define I2C_ESC_MAX   8     ///< Máximo de bytes que puede escribir una transacción (el DS3231 recibe registro + 7 datos)

/** Resultado de una transacción. */
typedef enum {
    I2C_OK,      ///< Terminó bien
    I2C_NACK,    ///< El dispositivo no respondió o rechazó un byte
    I2C_ERROR    ///< Otro error del bus, o la transacción no terminó en I2C_TIMEOUT_MS
} i2c_resultado_t;

/** Función de fin: se llama desde el ciclo principal, nunca desde la ISR. */
typedef void (*i2c_fin_t)(void *ctx, i2c_resultado_t resultado);

/** Una transacción: escribir n_esc bytes y, opcionalmente, leer n_lec bytes. */
typedef struct {
    uint8_t   bus;                 ///< 0 = I2C0, 1 = I2C1 (si no se pone, queda en 0)
    uint8_t   dir;                 ///< Dirección I2C de 7 bits
    uint8_t   n_esc;               ///< Bytes a escribir (0 a I2C_ESC_MAX)
    uint8_t   n_lec;               ///< Bytes a leer (0 si solo escribe)
    uint8_t   esc[I2C_ESC_MAX];    ///< Bytes a escribir (normalmente registro + datos)
    uint8_t  *lec;                 ///< Dónde guardar lo leído (debe seguir válido hasta el fin)
    i2c_fin_t fin;                 ///< Se llama al terminar (puede ser NULL)
    void     *ctx;                 ///< Dato del solicitante que se devuelve a `fin`
} i2c_trans_t;

/** Configura los dos buses y sus interrupciones. Se llama antes de iniciar la sesión. */
void i2c_irq_init(void);

/** Pone una transacción en la cola. Devuelve false (y la cuenta) si la cola está llena. */
bool i2c_irq_encolar(const i2c_trans_t *t);

/** Da un paso de la máquina del bus. Se llama cuando llega EV_I2C. */
void i2c_irq_paso(void);

/** true si no hay ninguna transacción en curso ni en cola (se puede tocar el reloj del bus). */
bool i2c_irq_inactivo(void);   /* los dos buses */

/** Transacciones abortadas por no terminar a tiempo. */
uint32_t i2c_irq_timeouts(void);

/** Solicitudes rechazadas por cola llena. */
uint32_t i2c_irq_perdidas(void);

#endif