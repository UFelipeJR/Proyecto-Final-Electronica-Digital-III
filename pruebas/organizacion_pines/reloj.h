/**
 * \file    reloj.h
 * \brief   Reloj del sistema en dos velocidades: normal (125 MHz) y bajo (12 MHz del cristal).
 * \details En reposo el reloj baja y el PLL del sistema se apaga; el ciclo principal sigue
 *          dormido en WFI y solo trabaja cuando llega una interrupción. Los cambios de
 *          velocidad solo se hacen con el I2C y la UART quietos, porque sus divisores
 *          dependen del reloj y cambiarlos a mitad de una transferencia la dañaría.
 *          Con el USB conectado el reloj no baja: el controlador USB necesita clk_sys alto.
 */
#ifndef RELOJ_H
#define RELOJ_H

#include <stdbool.h>

/** Baja a 12 MHz si es seguro hacerlo (si no, no hace nada y se vuelve a intentar luego). */
void reloj_bajo(void);

/**
 * Sube a 125 MHz si estaba bajo. Devuelve true cuando el reloj ya es el normal; false si
 * todavía hay una transferencia en curso y hay que reintentar en la próxima vuelta.
 */
bool reloj_normal(void);

/** true mientras el sistema corre con el reloj bajo. */
bool reloj_es_bajo(void);

#endif
