/**
 * \file    pantalla.c
 * \brief   Motor de pantalla por elementos.
 */
#include <string.h>
#include "pantalla.h"
#include "drivers/ili9488.h"
#include "eventos.h"

#define TEXTO_MAX  40u   ///< Caracteres que caben en la copia que se pasa al driver (480 px / 12 px de la fuente mediana)

static const pantalla_t *actual;
static uint64_t sucios;                 ///< Bit i = el elemento i está por redibujar
static char     copia[TEXTO_MAX + 1u];  ///< El driver lee el texto mientras dibuja: se le da una copia estable

void pantalla_mostrar(const pantalla_t *p){
    actual = p;
    sucios = (p->n >= PANTALLA_MAX_ELEMENTOS) ? ~0ull : ((1ull << p->n) - 1ull);
    eventos_publicar(EV_PANTALLA);
}

void pantalla_marcar(const pantalla_t *p, uint8_t id){
    if(p == actual && id < p->n){
        sucios |= 1ull << id;
        eventos_publicar(EV_PANTALLA);
    }
}

/** Pide el dibujo de un elemento. Devuelve false solo si el driver estaba ocupado (se reintenta). */
static bool dibujar(const elemento_t *e){
    switch(e->tipo){
    case EL_RECT:
        if(e->w == 0 || e->h == 0){
            return true;                               // nada que dibujar
        }
        return ili9488_rellenar_color(e->x, e->y, e->w, e->h, e->color);
    case EL_TEXTO:
        if(e->texto[0] == '\0'){
            return true;
        }
        strncpy(copia, e->texto, TEXTO_MAX);
        copia[TEXTO_MAX] = '\0';
        return ili9488_texto(e->x, e->y, e->fuente, copia);
    case EL_IMG:
        return ili9488_dibujar_px(e->x, e->y, e->w, e->h, e->img);
    default:
        return true;
    }
}

void pantalla_paso(void){
    if(sucios == 0 || ili9488_estado() != LCD_LISTO){
        return;
    }
    uint8_t id = (uint8_t)__builtin_ctzll(sucios);     // el elemento sucio de menor número
    if(dibujar(&actual->el[id])){
        sucios &= ~(1ull << id);
    }
}
