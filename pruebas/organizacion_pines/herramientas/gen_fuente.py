#!/usr/bin/env python3
"""Genera interfaz/fuente.h e interfaz/fuente.c: glifos ya convertidos a píxeles (3 bytes por píxel).

Uso, desde la raíz del proyecto:   python herramientas/gen_fuente.py
"""
import os

# Fuente de 5 x 7 puntos. Cada glifo son 7 filas de 5 columnas ('1' = encendido).
GLIFOS = {
    ' ': ["00000"] * 7,
    '0': ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    '1': ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    '2': ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
    '3': ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    '4': ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    '5': ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    '6': ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
    '7': ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    '8': ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    '9': ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    'A': ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    'B': ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    'C': ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    'K': ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    'L': ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    'O': ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    'P': ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    'S': ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    'T': ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    '%': ["11000", "11001", "00010", "00100", "01000", "10011", "00011"],
    '-': ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    'k': ["10000", "10000", "10010", "10100", "11000", "10100", "10010"],
    'c': ["00000", "00000", "01110", "10000", "10000", "10001", "01110"],
    'a': ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    'l': ["01100", "00100", "00100", "00100", "00100", "00100", "01110"],
    'U': ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    'R': ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    'I': ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    'N': ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    'E': ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    'M': ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    'G': ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
    'g': ["00000", "01111", "10001", "10001", "01111", "00001", "01110"],
    'D': ["11100", "10010", "10001", "10001", "10001", "10010", "11100"],
    'F': ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    'H': ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    'J': ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
    'Q': ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
    'V': ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
    'W': ["10001", "10001", "10001", "10101", "10101", "10101", "01010"],
    'X': ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
    'Y': ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    'Z': ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    '/': ["00000", "00001", "00010", "00100", "01000", "10000", "00000"],
    '.': ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
    'm': ["00000", "00000", "11010", "10101", "10101", "10001", "10001"],
}
# Tonos de gris de los fondos. Los rellenos del display son grises (R = G = B), y cada fuente
# lleva su fondo ya pintado, así que estos valores se exportan a fuente.h para usarlos iguales.
GRISES = {
    "FONDO":   0x00,      # fondo de la pantalla
    "BARRA":   0x30,      # barra superior
    "TARJETA": 0x20,      # tarjetas de los valores
}

MAYUS  = " ABCDEFGHIJKLMNOPQRSTUVWXYZ"     # el espacio va primero: es el carácter por defecto
DIGITOS = " 0123456789-"

# nombre, escala, color del texto (R, G, B), gris del fondo, caracteres que incluye
FUENTES = [
    ("TITULO", 3, (0xFF, 0xFF, 0xFF), GRISES["BARRA"],   MAYUS + "0123456789%-/."),  # 18 x 24, barra
    ("ETQ",    3, (0x9C, 0xA8, 0xB8), GRISES["TARJETA"], MAYUS + "kcalgm0123456789."),  # 18 x 24, etiquetas
    ("NUM_A",  6, (0x40, 0xD8, 0xFF), GRISES["TARJETA"], DIGITOS),                  # 36 x 48, cian
    ("NUM_B",  6, (0xFF, 0xA0, 0x30), GRISES["TARJETA"], DIGITOS),                  # 36 x 48, naranja
    ("AYUDA",  2, (0x80, 0x80, 0x80), GRISES["FONDO"],   MAYUS + "0123456789-m"),                    # 12 x 16, instrucciones
]


def pixeles(glifo, escala, fg, bg):
    """Devuelve los bytes (R, G, B) de la celda del glifo: 6 x 8 puntos, cada punto escala x escala."""
    ancho, alto = 6 * escala, 8 * escala
    salida = []
    for y in range(alto):
        for x in range(ancho):
            fila, col = y // escala, x // escala
            on = fila < 7 and col < 5 and glifo[fila][col] == '1'
            salida += list(fg) if on else [bg, bg, bg]
    return salida


def bytes_c(valores):
    lineas = []
    for i in range(0, len(valores), 24):
        lineas.append("    " + ", ".join("0x%02X" % v for v in valores[i:i + 24]) + ",")
    return "\n".join(lineas)


def main():
    os.makedirs("interfaz", exist_ok=True)

    h = ["/**", " * \\file    fuente.h", " * \\brief   Fuentes de la interfaz, ya convertidas a píxeles. Generado por herramientas/gen_fuente.py; no editar a mano.", " */",
         "#ifndef FUENTE_H", "#define FUENTE_H", "",
         "#include <stdint.h>", ""]
    for nombre, v in GRISES.items():
        h.append("#define FUENTE_GRIS_%-8s 0x%02Xu   /* fondo con el que se generaron las fuentes */" % (nombre, v))
    h += ["",
          "/** Una fuente: celdas de ancho x alto píxeles, 3 bytes por píxel. */",
          "typedef struct {",
          "    uint8_t ancho;",
          "    uint8_t alto;",
          "    const uint8_t *datos;    /* celdas seguidas, en el orden de sus caracteres */",
          "    const uint8_t *indice;   /* ASCII -> número de celda (0 = espacio si no lo tiene) */",
          "} fuente_t;", ""]
    c = ["/**", " * \\file    fuente.c", " * \\brief   Fuentes de la interfaz, ya convertidas a píxeles. Generado por herramientas/gen_fuente.py; no editar a mano.", " */",
         '#include "fuente.h"', ""]

    for nombre, escala, fg, bg, orden in FUENTES:
        datos = []
        for ch in orden:
            datos += pixeles(GLIFOS[ch], escala, fg, bg)
        tabla = [0] * 128
        for i, ch in enumerate(orden):
            tabla[ord(ch)] = i
        n = nombre.lower()
        c.append("/* %s: \"%s\" */" % (nombre, orden))
        c.append("static const uint8_t datos_%s[] = {" % n)
        c.append(bytes_c(datos))
        c.append("};")
        c.append("static const uint8_t indice_%s[128] = {" % n)
        c.append(bytes_c(tabla))
        c.append("};")
        c.append("const fuente_t FUENTE_%s = { %d, %d, datos_%s, indice_%s };" % (nombre, 6 * escala, 8 * escala, n, n))
        c.append("")
        h.append("extern const fuente_t FUENTE_%s;   /* celda de %d x %d */" % (nombre, 6 * escala, 8 * escala))

    h += ["", "#endif", ""]
    with open("interfaz/fuente.h", "w", encoding="utf-8") as f:
        f.write("\n".join(h))
    with open("interfaz/fuente.c", "w", encoding="utf-8") as f:
        f.write("\n".join(c) + "\n")
    print("Generados interfaz/fuente.h e interfaz/fuente.c")


main()
