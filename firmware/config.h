/**
 * \file    config.h
 * \brief   Pines y parámetros de configuración del Pip-Boy.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------------- Encoder KY-040 ---------------- */
#define ENC_CLK_PIN                 10u   ///< GPIO conectado a CLK
#define ENC_DT_PIN                  11u   ///< GPIO conectado a DT (debe ser el siguiente a CLK)
#define ENC_SW_PIN                  12u   ///< GPIO conectado al pulsador
#define ENC_MASK_ROT                ((1u << ENC_CLK_PIN) | (1u << ENC_DT_PIN))   ///< Máscara de los pines de rotación
#define ENC_TRANSICIONES_POR_CLIC   4     ///< Transiciones válidas que forman un "clic"
#define ENC_SENTIDO                 1     ///< Poner -1 si el giro sale invertido
#define ENC_MASK_SW                 (1u << ENC_SW_PIN)   ///< Máscara del pulsador
#define ENC_REBOTE_MS               20u   ///< Tiempo de antirrebote del pulsador

/* ---------------- Display ILI9488 (SPI0) ---------------- */
#define LCD_SPI            spi0
#define LCD_FREC_HZ        20000000u   ///< Frecuencia del SPI
#define LCD_CS_PIN         17u
#define LCD_SCK_PIN        18u
#define LCD_MOSI_PIN       19u
#define LCD_DC_PIN         20u         ///< 0 = comando, 1 = dato
#define LCD_RST_PIN        21u
#define LCD_ANCHO          480u
#define LCD_ALTO           320u
#define LCD_BL_PIN         22u         ///< Luz de fondo (PNP en el lado alto)
#define LCD_BL_ENCENDIDA   0u          ///< Nivel del pin que enciende la luz: 0
#define LCD_MADCTL         0x28u       ///< Orientación: 0x28 horizontal; 0xE8 = girada 180 grados

/* ---------------- Interfaz ---------------- */
#define T_MENU_A_INICIO_MS    15000u   ///< Sin tocar el encoder en el menú: vuelve al inicio
#define T_INICIO_A_REPOSO_MS  10000u   ///< Sin tocar el encoder en el inicio: se duerme la pantalla
#define CURSOR_MS             500u     ///< Medio periodo del cursor parpadeante del menú

#endif
