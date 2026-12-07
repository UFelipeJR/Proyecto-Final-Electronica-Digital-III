#!/usr/bin/env python3
"""Genera interfaz/fuente.h e interfaz/fuente.c para el panel de pruebas: 4 fuentes de 12 x 16 px
(3 bytes por pixel, fondo negro). Solo trae MAYUSCULAS, digitos y  . : - + % / =
Cualquier otro caracter se dibuja como espacio.

Uso, desde la raiz del proyecto:   python herramientas/gen_fuente.py
"""
import os

# Fuente de 5 x 7 puntos (la misma del ejemplo de organizacion, mas : + =)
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
    ':': ["00000", "01100", "01100", "00000", "01100", "01100", "00000"],
    '+': ["00000", "00100", "00100", "11111", "00100", "00100", "00000"],
    '=': ["00000", "00000", "11111", "00000", "11111", "00000", "00000"],
    '>': ["10000", "01000", "00100", "00010", "00100", "01000", "10000"],
}

CARACTERES = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-+%/=>"
ESCALA = 2                      # 6 x 8 puntos -> celda de 12 x 16 px
FONDO = 0x00

# nombre, color del texto (R, G, B)
FUENTES = [
    ("TIT", (0xFF, 0xFF, 0xFF)),   # titulo, blanco
    ("ETQ", (0x9C, 0xA8, 0xB8)),   # etiquetas, gris azulado
    ("VAL", (0x40, 0xFF, 0x70)),   # valores correctos, verde fosforo
    ("ERR", (0xFF, 0x50, 0x40)),   # fallos, rojo
]


def pixeles(glifo, fg):
    ancho, alto = 6 * ESCALA, 8 * ESCALA
    salida = []
    for y in range(alto):
        for x in range(ancho):
            fila, col = y // ESCALA, x // ESCALA
            on = fila < 7 and col < 5 and glifo[fila][col] == "1"
            salida += list(fg) if on else [FONDO, FONDO, FONDO]
    return salida


def bytes_c(valores):
    return "\n".join("    " + ", ".join("0x%02X" % v for v in valores[i:i + 24]) + ","
                     for i in range(0, len(valores), 24))


def main():
    os.makedirs("interfaz", exist_ok=True)
    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef FUENTE_H", "#define FUENTE_H", "", "#include <stdint.h>", "",
         "/** Una fuente: celdas de ancho x alto pixeles, 3 bytes por pixel. */",
         "typedef struct {",
         "    uint8_t ancho;",
         "    uint8_t alto;",
         "    const uint8_t *datos;    /* celdas seguidas, en el orden de CARACTERES */",
         "    const uint8_t *indice;   /* ASCII -> numero de celda (0 = espacio si no lo tiene) */",
         "} fuente_t;", ""]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "fuente.h"', ""]
    for nombre, fg in FUENTES:
        datos = []
        for ch in CARACTERES:
            datos += pixeles(GLIFOS[ch], fg)
        tabla = [0] * 128
        for i, ch in enumerate(CARACTERES):
            tabla[ord(ch)] = i
        n = nombre.lower()
        c.append("/* %s: \"%s\" */" % (nombre, CARACTERES))
        c.append("static const uint8_t datos_%s[] = {" % n)
        c.append(bytes_c(datos))
        c.append("};")
        c.append("static const uint8_t indice_%s[128] = {" % n)
        c.append(bytes_c(tabla))
        c.append("};")
        c.append("const fuente_t FUENTE_%s = { %d, %d, datos_%s, indice_%s };" % (nombre, 6 * ESCALA, 8 * ESCALA, n, n))
        c.append("")
        h.append("extern const fuente_t FUENTE_%s;   /* celda de %d x %d */" % (nombre, 6 * ESCALA, 8 * ESCALA))
    h += ["", "#endif", ""]
    with open("interfaz/fuente.h", "w", encoding="utf-8") as f:
        f.write("\n".join(h))
    with open("interfaz/fuente.c", "w", encoding="utf-8") as f:
        f.write("\n".join(c) + "\n")
    print("Generados interfaz/fuente.h e interfaz/fuente.c")


main()
