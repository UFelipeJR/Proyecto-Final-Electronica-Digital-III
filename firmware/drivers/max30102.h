#ifndef MAX30102_H
#define MAX30102_H

#include <stdbool.h>
#include <stdint.h>

#define MAX_ADDR      0x57u
#define MAX_INT_PIN   7u          /* INT, activo en bajo */

typedef enum {
    MAX_APAGADO,    /* aun no se inicia */
    MAX_ID,         /* leyendo el PART_ID */
    MAX_RESET,      /* reset enviado */
    MAX_ESPERA,     /* esperando que termine el reset (alarma) */
    MAX_CONFIG,     /* escribiendo la tabla de configuracion */
    MAX_LIMPIA,     /* leyendo el estado para limpiar interrupciones pendientes */
    MAX_LISTO,      /* midiendo */
    MAX_FALLO       /* un paso fallo */
} max_estado_t;

/* Configura el pin INT y arranca la configuracion. Llamar despues de i2c_irq_init(). */
void max30102_iniciar(void);

/* Procesa eventos del driver (EV_MAX_INT, EV_MAX_TIMER). */
void max30102_paso(uint32_t ev);

/* Procesa UNA muestra del lote. Se llama con EV_MAX_MUESTRA.
   Devuelve true si entrego una muestra (18 bits cada canal). */
bool max30102_muestra(uint32_t *red, uint32_t *ir);

/* Pone el sensor en modo de apagado (SHDN) y deja de atenderlo. Solo se vuelve a iniciar reiniciando el equipo. */
void max30102_apagar(void);

max_estado_t max30102_estado(void);
uint8_t      max30102_part_id(void);
uint32_t     max30102_lotes(void);          /* lotes leidos del FIFO */
uint32_t     max30102_fifo_perdidas(void);  /* muestras perdidas por desbordamiento del FIFO */
uint32_t     max30102_errores(void);        /* transacciones I2C fallidas */
bool         max30102_int_activo(void);     /* true si INT esta en bajo ahora */

#endif /* MAX30102_H */
