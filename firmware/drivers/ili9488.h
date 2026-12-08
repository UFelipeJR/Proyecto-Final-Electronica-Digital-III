/**
 * \file    ili9488.h
 * \brief   Driver no bloqueante del display ILI9488 (SPI0 + DMA).
 */
#ifndef ILI9488_H
#define ILI9488_H

#include <stdint.h>
#include <stdbool.h>
#include "interfaz/fuente.h"
#include "interfaz/colores.h"

/** Estados de la máquina del driver. */
typedef enum {
    LCD_APAGADO = 0,   ///< 0: no iniciado
    LCD_INICIANDO,     ///< 1: enviando la secuencia de arranque
    LCD_LISTO,         ///< 2: sin trabajo, acepta uno nuevo
    LCD_OCUPADO,       ///< 3: enviando una región por DMA
    LCD_FALLO,         ///< 4: algo salió mal
    LCD_DORMIDO        ///< 5: panel y luz apagados; la imagen se conserva
} lcd_estado_t;

/** Configura SPI, DMA y pines, y lanza la secuencia de arranque. Se llama antes de la sesión. */
void ili9488_iniciar(void);

/** Se llama desde el loop cuando llega EV_PANTALLA_FIN o EV_LCD_TIMER: avanza la máquina. */
void ili9488_paso(uint32_t ev);

/** Estado del display. Solo se puede dibujar, dormir o despertar con LCD_LISTO o LCD_DORMIDO. */
lcd_estado_t ili9488_estado(void);

/**
 * Apaga la luz de fondo y pone el panel en reposo (DISPOFF + SLPIN). No bloquea:
 * el driver pasa a LCD_DORMIDO cuando termina. Devuelve false si estaba ocupado.
 */
/** Cambia el brillo de la luz de fondo (5 a 100 %). Vale en el acto si la luz está encendida; si no, queda para cuando se encienda. */
void ili9488_brillo(uint8_t pct);

bool ili9488_dormir(void);

/**
 * Saca el panel de reposo (SLPOUT, 120 ms, DISPON) y enciende la luz. Vuelve a LCD_LISTO
 * con la imagen que tenía. Devuelve false si no estaba dormido.
 */
bool ili9488_despertar(void);

/**
 * Rellena un rectángulo con un tono de gris (0 = negro, 255 = blanco).
 * Devuelve false si el driver está ocupado: se vuelve a intentar en otra vuelta.
 */
bool ili9488_rellenar_gris(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, uint8_t gris);

/**
 * Rellena un rectángulo con un color de la paleta (ver interfaz/colores.h). Los rellenos grandes
 * se mandan por trozos de PATRON_BYTES: cada trozo avisa con EV_PANTALLA_FIN.
 * Devuelve false si el driver está ocupado.
 */
bool ili9488_rellenar_color(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, color_t color);

/**
 * Dibuja un rectángulo de píxeles ya convertidos (3 bytes por píxel) que viven en flash o RAM.
 * `px` debe seguir válido hasta que el driver vuelva a LCD_LISTO.
 */
bool ili9488_dibujar_px(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, const uint8_t *px);

/**
 * Dibuja una cadena carácter por carácter desde (x, y). `s` debe seguir válida
 * hasta que el driver vuelva a LCD_LISTO. Devuelve false si está ocupado.
 */
bool ili9488_texto(uint16_t x, uint16_t y, const fuente_t *f, const char *s);

#endif
