/**
 * \file    potencia.h
 * \brief   Medición de la potencia media del sistema en ventanas de tiempo.
 * \details Con cada resultado nuevo del INA226 (promedio continuo de ~1.13 s, sin huecos)
 *          calcula P = V x I y lo acumula. Al cumplirse POTENCIA_VENTANA_S cierra la ventana
 *          y envía por UART una línea CSV:
 *
 *          POT,ventana,estado,dur_ms,n,P_med_uW,P_min_uW,P_max_uW,I_med_uA,V_med_mV
 *
 *          - estado: CAMINANDO, ACTIVO (encendido sin caminar), REPOSO o MIXTA (el estado
 *            cambió dentro de la ventana: no sirve para comparar condiciones).
 *          - P_min y P_max son los extremos de los resultados de 1.13 s, no picos instantáneos.
 *          - La medición mide todo lo que queda después del shunt (Pico, pantalla, módulos,
 *            pérdidas del DC-DC), y en reposo incluye los despertares.
 */
#ifndef POTENCIA_H
#define POTENCIA_H

/** Prepara la medición y deja pendiente el encabezado del CSV. Se llama antes de la sesión. */
void potencia_init(void);

/** Se llama en cada vuelta del loop: toma el resultado nuevo del INA226, si lo hay, y envía líneas. */
void potencia_paso(void);

#endif
