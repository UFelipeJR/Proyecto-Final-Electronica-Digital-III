#ifndef I2C_IRQ_H
#define I2C_IRQ_H

#include <stdbool.h>
#include <stdint.h>

#define I2C_SDA_PIN     4u
#define I2C_SCL_PIN     5u
#define I2C_FREC_HZ     400000u
#define I2C_TIMEOUT_MS  50u      /* plazo de una transaccion */
#define I2C_ESC_MAX     4        /* bytes maximos que escribe una transaccion */

typedef enum { I2C_OK, I2C_NACK, I2C_ERROR } i2c_resultado_t;

/* Se llama desde el ciclo principal, nunca desde la ISR. */
typedef void (*i2c_fin_t)(void *ctx, i2c_resultado_t resultado);

/* Una transaccion: escribir n_esc bytes y, opcionalmente, leer n_lec bytes. */
typedef struct {
    uint8_t   dir;                 /* direccion de 7 bits */
    uint8_t   n_esc;               /* bytes a escribir (0 a I2C_ESC_MAX) */
    uint16_t  n_lec;               /* bytes a leer (0 si solo escribe) */
    uint8_t   esc[I2C_ESC_MAX];    /* normalmente registro + datos */
    uint8_t  *lec;                 /* donde guardar lo leido (debe seguir valido hasta el fin) */
    i2c_fin_t fin;                 /* puede ser NULL */
    void     *ctx;
} i2c_trans_t;

/* Configura el bus y su interrupcion. Se llama antes del ciclo principal. */
void i2c_irq_init(void);

/* Pone una transaccion en la cola (solo desde el ciclo principal). false si esta llena. */
bool i2c_irq_encolar(const i2c_trans_t *t);

/* Da un paso del bus: cierra la transaccion terminada y arranca la siguiente.
   Se llama cuando llega EV_I2C0 o EV_I2C_PLAZO. */
void i2c_irq_paso(uint32_t ev);

uint32_t i2c_irq_timeouts(void);   /* transacciones abortadas por plazo */
uint32_t i2c_irq_perdidas(void);   /* solicitudes rechazadas por cola llena */

#endif /* I2C_IRQ_H */
