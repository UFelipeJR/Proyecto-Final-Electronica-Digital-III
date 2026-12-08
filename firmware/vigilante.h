/**
 * \file    vigilante.h
 * \brief   Watchdog de hardware alimentado desde el ciclo principal.
 * \details Una alarma publica EV_VIGILANTE cada VIGILANTE_MS y el main alimenta el watchdog al atender ese evento. Si el
 *          programa se cuelga y el main deja de atender eventos, el watchdog reinicia el equipo tras WDT_MS.
 *          No depende del RTC: funciona aunque no llegue la marca de 1 s.
 */
#ifndef VIGILANTE_H
#define VIGILANTE_H

/** Activa el watchdog y arranca la alarma. Llamar al final de la inicialización. */
void vigilante_iniciar(void);

/** Se llama con EV_VIGILANTE: alimenta el watchdog. */
void vigilante_paso(void);

#endif
