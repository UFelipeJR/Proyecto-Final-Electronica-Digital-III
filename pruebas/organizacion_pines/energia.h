/**
 * \file    energia.h
 * \brief   Gestión de energía: entra en reposo tras la inactividad y vuelve al caminar.
 * \details
 *  - ACTIVO -> REPOSO: más de REPOSO_INACTIVIDAD_MS desde el fin de la última marcha.
 *    El uso del encoder no reinicia ese intervalo.
 *  - REPOSO -> ACTIVO: se confirma una marcha (MARCHA_PASOS_CONFIRMA pasos seguidos).
 *    Un movimiento suelto se analiza pero no despierta la pantalla ni reinicia la espera.
 *  - Con la pantalla dormida el reloj del sistema baja (reloj.h); se restaura antes de
 *    volver a encenderla.
 *  - Consulta: tocar el encoder en reposo enciende la pantalla un momento (REPOSO_CONSULTA_MS
 *    desde el último toque) sin que eso cuente como actividad; luego vuelve directo al reposo.
 */
#ifndef ENERGIA_H
#define ENERGIA_H

#include <stdint.h>
#include <stdbool.h>

/** Arranca en ACTIVO. `ahora_ms` es el instante actual. */
void energia_init(uint32_t ahora_ms);

/**
 * Avisa que el usuario tocó el encoder. Devuelve true si el toque solo sirvió para
 * despertar la pantalla (no debe tomarse como una orden).
 */
bool energia_toque(uint32_t ahora_ms);

/** Deja el sistema en reposo de forma definitiva (batería agotada): el encoder y la marcha ya no despiertan. */
void energia_apagar(void);

/** Decide el estado y pide al display dormir o despertar. Se llama en cada vuelta del loop. */
void energia_paso(uint32_t ahora_ms);

/** true mientras el sistema está (o va hacia) el reposo: no se debe dibujar. */
bool energia_en_reposo(void);

#endif
