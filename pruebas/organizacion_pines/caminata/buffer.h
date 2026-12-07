/**
 * \file    buffer.h
 * \brief   Cola circular para pasar datos de una ISR al ciclo principal.
 *
 * \details La ISR deja cada dato nuevo en el buffer (escribe) y el ciclo
 *          principal los va sacando cuando le toca (lee), del más antiguo al
 *          más nuevo. Si el ciclo principal no alcanza a leer y el buffer se
 *          llena, el dato nuevo se descarta y queda contado en `perdidos`,
 *          para saber siempre si se perdió información.
 *
 * \note    Reglas para que funcione bien:
 *          - Una sola ISR escribe y un solo lugar (el ciclo principal) lee.
 *            Así cada contador lo modifica un solo lado y no hace falta
 *            apagar las interrupciones.
 *          - La capacidad debe ser potencia de 2 (4, 8, 16, ...), porque el
 *            índice se calcula con una máscara y no con una división.
 *          - La capacidad máxima es 32768 elementos.
 */
#ifndef BUFFER_H
#define BUFFER_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t *datos;                 ///< Almacenamiento, lo entrega quien crea el buffer
    uint16_t tam_elem;              ///< Bytes por elemento
    uint16_t capacidad;             ///< Número de elementos (potencia de 2)
    volatile uint16_t cab;          ///< Contador de escrituras (solo lo modifica el productor)
    volatile uint16_t col;          ///< Contador de lecturas (solo lo modifica el consumidor)
    volatile uint32_t perdidos;     ///< Elementos descartados por buffer lleno
} buffer_t;

/** Prepara el buffer. Se llama antes de iniciar la sesión, fuera de las ISR. */
void buffer_init(buffer_t *b, void *almacen, uint16_t tam_elem, uint16_t capacidad);

/** Productor: agrega un elemento. Devuelve false (y cuenta la pérdida) si está lleno. */
bool buffer_escribir(buffer_t *b, const void *elem);

/** Consumidor: saca el elemento más antiguo. Devuelve false si está vacío. */
bool buffer_leer(buffer_t *b, void *elem);

/** Cantidad de elementos pendientes por leer. */
uint16_t buffer_cantidad(const buffer_t *b);

/** Total de elementos perdidos desde que se inició el buffer. */
uint32_t buffer_perdidos(const buffer_t *b);

#endif