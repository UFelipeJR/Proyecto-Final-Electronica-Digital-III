/**
 * \file    buffer.c
 * \brief   Implementación del buffer circular.
 */
#include "buffer.h"
#include <string.h>
#include <assert.h>

/// Impide que el compilador reordene accesos a memoria a través de este punto
#define BARRERA() __asm volatile("" ::: "memory")

void buffer_init(buffer_t *b, void *almacen, uint16_t tam_elem, uint16_t capacidad){
    assert(capacidad != 0 && (capacidad & (capacidad - 1)) == 0);   // potencia de 2
    b->datos = (uint8_t *)almacen;
    b->tam_elem = tam_elem;
    b->capacidad = capacidad;
    b->cab = 0;
    b->col = 0;
    b->perdidos = 0;
}

bool buffer_escribir(buffer_t *b, const void *elem){
    uint16_t cab = b->cab;
    if((uint16_t)(cab - b->col) >= b->capacidad){
        b->perdidos++;                          // lleno: se descarta y se cuenta
        return false;
    }
    memcpy(&b->datos[(cab & (b->capacidad - 1)) * b->tam_elem], elem, b->tam_elem);
    BARRERA();                                  // primero el dato...
    b->cab = cab + 1;                           // ...después se publica
    return true;
}

bool buffer_leer(buffer_t *b, void *elem){
    uint16_t col = b->col;
    if(b->cab == col){
        return false;                           // vacío
    }
    memcpy(elem, &b->datos[(col & (b->capacidad - 1)) * b->tam_elem], b->tam_elem);
    BARRERA();                                  // primero se copia el dato...
    b->col = col + 1;                           // ...después se libera el espacio
    return true;
}

uint16_t buffer_cantidad(const buffer_t *b){
    return (uint16_t)(b->cab - b->col);
}

uint32_t buffer_perdidos(const buffer_t *b){
    return b->perdidos;
}