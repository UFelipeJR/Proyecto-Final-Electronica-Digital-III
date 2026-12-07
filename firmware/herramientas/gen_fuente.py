#!/usr/bin/env python3
"""Genera interfaz/fuente, figura y colores del Pip-Boy: fuentes de varios tamanos y colores
(3 bytes por pixel) y la figura central ya expandida. Solo trae MAYUSCULAS, digitos y signos.
Cualquier otro caracter se dibuja como espacio.

Uso, desde la raiz del proyecto:   python herramientas/gen_fuente.py
"""
import os
import re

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
    '[': ["01110", "01000", "01000", "01000", "01000", "01000", "01110"],
    ']': ["01110", "00010", "00010", "00010", "00010", "00010", "01110"],
    '_': ["00000", "00000", "00000", "00000", "00000", "00000", "11111"],
    ',': ["00000", "00000", "00000", "00000", "01100", "00100", "01000"],
    '?': ["01110", "10001", "00001", "00010", "00100", "00000", "00100"],
    '!': ["00100", "00100", "00100", "00100", "00100", "00000", "00100"],
}

CARACTERES = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-+%/=>[]_,?!"
DIGITOS = " 0123456789:/"

# Paleta fosforo verde (R, G, B)
COLORES = {
    "NEG": (0,   0,   0),     # negro
    "GLO": (0,   28,  8),     # verde muy oscuro: zona iluminada del fondo (multiplos de 4: el panel usa 6 bits)
    "CAJ": (0,   70,  20),    # verde oscuro (fondo de las cajas)
    "OSC": (0,   70,  20),    # verde oscuro (tinta)
    "MED": (0,   160, 40),    # verde medio
    "BRI": (40,  255, 70),    # verde brillo
}
BARRIDO_PCT = 55      # brillo (%) de la tinta en las filas impares: efecto de lineas de barrido
PATRON_BYTES = 1536   # bytes de cada patron de relleno (512 pixeles)

# nombre, escala (1 = celda de 6x8, 2 = 12x16, 3 = 18x24, 9 = 54x72), tinta, fondo, caracteres
FUENTES = [
    ("P_MED_CAJ", 1, "MED", "CAJ", CARACTERES),   # etiquetas pequenas de las cajas
    ("M_BRI_NEG", 2, "BRI", "NEG", CARACTERES),   # encabezado y cursor (sobre negro)
    ("M_MED_NEG", 2, "MED", "NEG", CARACTERES),   # pestanas (sobre negro)
    ("M_BRI_CAJ", 2, "BRI", "CAJ", CARACTERES),   # valores dentro de las cajas y de la barra
    ("M_NEG_BRI", 2, "NEG", "BRI", CARACTERES),   # texto oscuro sobre una caja brillante (dia de la semana)
    ("M_BRI_GLO", 2, "BRI", "GLO", CARACTERES),   # sobre la zona iluminada: subseccion activa, anio
    ("M_MED_GLO", 2, "MED", "GLO", CARACTERES),   # sobre la zona iluminada: rotulos y subseccion elegida
    ("M_OSC_GLO", 2, "OSC", "GLO", CARACTERES),   # sobre la zona iluminada: subsecciones inactivas
    ("G_BRI_GLO", 3, "BRI", "GLO", CARACTERES),   # valores grandes de los lados del menu
    ("XL_BRI_GLO", 9, "BRI", "GLO", DIGITOS),     # fecha grande de la pantalla de inicio
]

# Iconos: dibujo en puntos ('X' = tinta), ampliado por la escala. nombre, escala, tinta, fondo, filas
ICONOS = [
    ("PASOS", 2, "BRI", "NEG", [
        "....XXX......",
        "....XXXX.....",
        "....XXXXX....",
        "....XXXXXXX..",
        "..XXXXXXXXXXX",
        ".XXXXXXXXXXXX",
        "XXXXXXXXXXXXX",
        "XXXXXXXXXXXXX"]),
    ("SOL", 2, "BRI", "NEG", [
        "......X.......",
        "..X...X...X...",
        "...X.XXX.X....",
        "....XXXXX.....",
        "XX.XXXXXXX.XX.",
        "....XXXXX.....",
        "XXXXXXXXXXXXXX",
        "..XXXXXXXXXX.."]),
    ("RAYO", 2, "BRI", "CAJ", [
        "....XXX.",
        "...XXX..",
        "..XXX...",
        ".XXXXXX.",
        "...XXX..",
        "..XXX...",
        ".XXX....",
        ".XX....."]),
]

# Fondo: negro, con una zona central plana de color GLO cuyos bordes se desvanecen hacia el negro.
# Todo el texto dinamico que va sobre la zona usa fuentes con fondo GLO, asi no se ven cajas.
ZONA = (12, 46, 456, 214)     # x, y, ancho, alto de la zona plana
DESVANECE = 10                # pixeles que tarda en llegar al negro fuera de la zona
PANTALLA_ANCHO = 480
PANTALLA_ALTO = 320
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]   # patron de puntos para suavizar

# Figura central: imagen de 2 bits por pixel, ampliada por NUM/DEN (3/2 = 1,5x) por vecino mas cercano
FIGURA_FUENTE = "herramientas/figura_2bpp.c"
FIGURA_ANCHO = 71
FIGURA_ALTO = 140
FIGURA_NUM = 3
FIGURA_DEN = 2
FIGURA_PALETA = ["GLO", "OSC", "MED", "BRI"]


def atenuar(color):
    """Color de una fila impar: la misma tinta con menos brillo (lineas de barrido)."""
    return tuple(c * BARRIDO_PCT // 100 for c in color)


def pixeles(glifo, escala, tinta, fondo):
    ancho, alto = 6 * escala, 8 * escala
    salida = []
    for y in range(alto):
        for x in range(ancho):
            fila, col = y // escala, x // escala
            on = fila < 7 and col < 5 and glifo[fila][col] == "1"
            ink = atenuar(COLORES[tinta]) if y % 2 else COLORES[tinta]
            salida += list(ink if on else COLORES[fondo])
    return salida


def bytes_c(valores):
    return "\n".join("    " + ", ".join("0x%02X" % v for v in valores[i:i + 24]) + ","
                     for i in range(0, len(valores), 24))


def generar_fuentes():
    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef FUENTE_H", "#define FUENTE_H", "", "#include <stdint.h>", "",
         "/** Una fuente: celdas de ancho x alto pixeles, 3 bytes por pixel. */",
         "typedef struct {",
         "    uint8_t ancho;",
         "    uint8_t alto;",
         "    const uint8_t *datos;    /* celdas seguidas, en el orden de sus caracteres */",
         "    const uint8_t *indice;   /* ASCII -> numero de celda (0 = espacio si no lo tiene) */",
         "} fuente_t;", "",
         "/* FUENTE_<tamano>_<tinta>_<fondo>: P/M/G/XL = celda de 6x8, 12x16, 18x24, 54x72;",
         "   BRI/MED/OSC = verde brillo, medio, oscuro; NEG = negro, CAJ = fondo de las cajas. */"]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "fuente.h"', ""]
    for nombre, escala, tinta, fondo, caracteres in FUENTES:
        datos = []
        for ch in caracteres:
            datos += pixeles(GLIFOS[ch], escala, tinta, fondo)
        tabla = [0] * 128
        for i, ch in enumerate(caracteres):
            tabla[ord(ch)] = i
        n = nombre.lower()
        c.append("/* %s: \"%s\" */" % (nombre, caracteres))
        c.append("static const uint8_t indice_%s[128] = {" % n)
        c.append(bytes_c(tabla))
        c.append("};")
        c.append("static const uint8_t datos_%s[] = {" % n)
        c.append(bytes_c(datos))
        c.append("};")
        c.append("const fuente_t FUENTE_%s = { %d, %d, datos_%s, indice_%s };" % (nombre, 6 * escala, 8 * escala, n, n))
        c.append("")
        h.append("extern const fuente_t FUENTE_%s;   /* celda de %d x %d */" % (nombre, 6 * escala, 8 * escala))
    h += ["", "#endif", ""]
    open("interfaz/fuente.h", "w", encoding="utf-8").write("\n".join(h))
    open("interfaz/fuente.c", "w", encoding="utf-8").write("\n".join(c) + "\n")


def generar_iconos():
    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef ICONOS_H", "#define ICONOS_H", "", "#include <stdint.h>", ""]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "iconos.h"', ""]
    for nombre, escala, tinta, fondo, filas in ICONOS:
        ancho, alto = len(filas[0]) * escala, len(filas) * escala
        px = []
        for y in range(alto):
            for x in range(ancho):
                on = filas[y // escala][x // escala] == "X"
                ink = atenuar(COLORES[tinta]) if y % 2 else COLORES[tinta]
                px += list(ink if on else COLORES[fondo])
        n = nombre.lower()
        h.append("#define ICONO_%s_ANCHO  %d" % (nombre, ancho))
        h.append("#define ICONO_%s_ALTO   %d" % (nombre, alto))
        h.append("extern const uint8_t icono_%s_px[%d];" % (n, len(px)))
        h.append("")
        c.append("const uint8_t icono_%s_px[%d] = {" % (n, len(px)))
        c.append(bytes_c(px))
        c.append("};")
        c.append("")
    h += ["#endif", ""]
    open("interfaz/iconos.h", "w", encoding="utf-8").write("\n".join(h))
    open("interfaz/iconos.c", "w", encoding="utf-8").write("\n".join(c))


def expandir_figura(crudo, num, den):
    """Devuelve (ancho, alto, pixeles) de la figura ampliada por num/den (vecino mas cercano)."""
    def indice(x, y):
        i = y * FIGURA_ANCHO + x
        return (crudo[i >> 2] >> (6 - 2 * (i & 3))) & 3

    ancho = FIGURA_ANCHO * num // den
    alto = FIGURA_ALTO * num // den
    px = []
    for y in range(alto):
        for x in range(ancho):
            k = indice(x * den // num, y * den // num)
            color = COLORES[FIGURA_PALETA[k]]
            px += list(atenuar(color) if (y % 2 and k != 0) else color)
    return ancho, alto, px


def generar_figura():
    texto = open(FIGURA_FUENTE, encoding="utf-8").read()
    texto = texto[texto.index("{"):]
    crudo = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]{2})", texto)]
    n = FIGURA_ANCHO * FIGURA_ALTO
    assert len(crudo) == (n + 3) // 4, "la figura no mide lo esperado: %d bytes" % len(crudo)

    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef FIGURA_H", "#define FIGURA_H", "", "#include <stdint.h>", ""]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "figura.h"', ""]
    # nombre, prefijo, num, den: la grande va en la pantalla de inicio y la chica en el menu
    for nombre, prefijo, num, den in [("figura_px", "FIGURA", FIGURA_NUM, FIGURA_DEN), ("figura_chica_px", "FIGURA_CHICA", 1, 1)]:
        ancho, alto, px = expandir_figura(crudo, num, den)
        h.append("#define %s_ANCHO  %d" % (prefijo, ancho))
        h.append("#define %s_ALTO   %d" % (prefijo, alto))
        h.append("/** Pixeles ya convertidos (3 bytes por pixel), listos para ili9488_dibujar_px(). */")
        h.append("extern const uint8_t %s[%d];" % (nombre, len(px)))
        h.append("")
        c.append("const uint8_t %s[%d] = {" % (nombre, len(px)))
        c.append(bytes_c(px))
        c.append("};")
        c.append("")
    h += ["#endif", ""]
    open("interfaz/figura.h", "w", encoding="utf-8").write("\n".join(h))
    open("interfaz/figura.c", "w", encoding="utf-8").write("\n".join(c))


def generar_fondo():
    zx, zy, zw, zh = ZONA
    plano = COLORES["GLO"]
    px = []
    for y in range(PANTALLA_ALTO):
        for x in range(PANTALLA_ANCHO):
            dx = max(zx - x, 0, x - (zx + zw - 1))
            dy = max(zy - y, 0, y - (zy + zh - 1))
            d = (dx * dx + dy * dy) ** 0.5
            t = max(0.0, 1.0 - d / DESVANECE)
            t = t * t * (3 - 2 * t)                          # suave en los dos extremos
            umbral = BAYER[y & 3][x & 3] / 16.0
            for c in plano:
                niveles = c / 4.0 * t                        # el panel solo distingue multiplos de 4
                q = int(niveles)
                if niveles - q > umbral:
                    q += 1
                px.append(min(q * 4, c))
    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef FONDO_H", "#define FONDO_H", "", "#include <stdint.h>", "",
         "/** Fondo de pantalla completa (480 x 320, 3 bytes por pixel): zona iluminada con bordes suaves. */",
         "extern const uint8_t fondo_px[%d];" % len(px), "", "#endif", ""]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "fondo.h"', "",
         "const uint8_t fondo_px[%d] = {" % len(px), bytes_c(px), "};", ""]
    open("interfaz/fondo.h", "w", encoding="utf-8").write("\n".join(h))
    open("interfaz/fondo.c", "w", encoding="utf-8").write("\n".join(c))


def generar_colores():
    nombres = list(COLORES.keys())
    h = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */",
         "#ifndef COLORES_H", "#define COLORES_H", "", "#include <stdint.h>", "",
         "/** Colores de la paleta. CAJ y OSC son el mismo verde oscuro (fondo de cajas / tinta). */",
         "typedef enum {"]
    h += ["    COL_%s," % n for n in nombres]
    h += ["    N_COLORES", "} color_t;", "",
          "#define PATRON_BYTES  %du   /* 512 pixeles de un mismo color (multiplo de 3) */" % PATRON_BYTES, "",
          "/** Patron de PATRON_BYTES bytes del color pedido, en flash, para los rellenos por DMA. */",
          "extern const uint8_t *const colores_patron[N_COLORES];", "", "#endif", ""]
    c = ["/* Generado por herramientas/gen_fuente.py; no editar a mano. */", '#include "colores.h"', ""]
    for n in nombres:
        c.append("static const uint8_t patron_%s[PATRON_BYTES] = {" % n.lower())
        c.append(bytes_c(list(COLORES[n]) * (PATRON_BYTES // 3)))
        c.append("};")
        c.append("")
    c.append("const uint8_t *const colores_patron[N_COLORES] = {")
    c += ["    patron_%s," % n.lower() for n in nombres]
    c += ["};", ""]
    open("interfaz/colores.h", "w", encoding="utf-8").write("\n".join(h))
    open("interfaz/colores.c", "w", encoding="utf-8").write("\n".join(c))


def main():
    os.makedirs("interfaz", exist_ok=True)
    generar_fuentes()
    generar_iconos()
    generar_figura()
    generar_fondo()
    generar_colores()
    print("Generados interfaz/fuente, iconos, figura, fondo y colores")


main()
