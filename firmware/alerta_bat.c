/**
 * \file    alerta_bat.c
 * \brief   Patrones de aviso de batería baja.
 */
#include <stdint.h>
#include "alerta_bat.h"
#include "config.h"
#include "eventos.h"
#include "bateria.h"
#include "senal_ble.h"
#include "bajo_consumo.h"
#include "pico/time.h"
#include "drivers/actuadores.h"
#include "drivers/ina226.h"
#include "interfaz/menu.h"

/** Un paso del patrón: qué actuadores quedan encendidos y cuánto dura. */
typedef struct {
    bool     buzzer;
    bool     motor;
    bool     leds;
    uint16_t ms;
} paso_t;

#define N_PASOS(p)   ((uint8_t)(sizeof(p) / sizeof((p)[0])))

/** BAJA: doble pitido con una vibración que lo acompaña. */
static const paso_t P_BAJA[] = {
    { true,  true,  false, ALERTA_PITIDO_MS },
    { false, true,  false, ALERTA_PAUSA_MS  },
    { true,  true,  false, ALERTA_PITIDO_MS },
};

/** CRITICA: triple pitido con destellos de los LEDs y sin motor (su arranque hace caer la tensión de las pilas). */
static const paso_t P_CRITICA[] = {
    { true,  false, true,  ALERTA_PITIDO_MS },
    { false, false, false, ALERTA_PAUSA_MS  },
    { true,  false, true,  ALERTA_PITIDO_MS },
    { false, false, false, ALERTA_PAUSA_MS  },
    { true,  false, true,  ALERTA_PITIDO_MS },
};

/** ESTRES: un pitido con dos vibraciones. */
static const paso_t P_ESTRES[] = {
    { true,  true,  false, ALERTA_PITIDO_MS },
    { false, false, false, ALERTA_PAUSA_MS  },
    { false, true,  false, ALERTA_PITIDO_MS },
};

/** Bluetooth conectado: un pitido corto. Desconectado: uno largo. */
static const paso_t P_BLE_CONECTA[]    = { { true, false, false, ALERTA_CORTO_MS } };
static const paso_t P_BLE_DESCONECTA[] = { { true, false, false, ALERTA_MEDIO_MS } };

/** SENSOR: dos pitidos largos. */
static const paso_t P_SENSOR[] = {
    { true,  false, false, ALERTA_MEDIO_MS },
    { false, false, false, ALERTA_PAUSA_MS },
    { true,  false, false, ALERTA_MEDIO_MS },
};

/** QUIETO: una vibración, sin sonido. */
static const paso_t P_QUIETO[] = { { false, true, false, ALERTA_VIBRA_QUIETO_MS } };

/** AGOTADA: un pitido largo; el motor vibra durante la primera parte. */
static const paso_t P_AGOTADA[] = {
    { true,  true,  false, ALERTA_VIBRA_LARGA_MS },
    { true,  false, false, ALERTA_LARGO_MS - ALERTA_VIBRA_LARGA_MS },
};

static bat_nivel_t   nivel = BAT_NORMAL;
static const paso_t *patron;
static uint8_t       n_patron;
static uint8_t       idx;
static bool          activa;
static bool          usa_leds;       ///< El patrón en curso maneja los LEDs

/** Corre en la IRQ de la alarma: solo avisa al ciclo principal. */
static int64_t paso_cb(alarm_id_t id, void *dato){
    (void)id;
    (void)dato;
    eventos_publicar(EV_ALERTA);
    return 0;
}

/** Deja el buzzer y el motor apagados y los LEDs como los quiere el Bluetooth. */
static void terminar(void){
    activa = false;
    actuadores_poner(ACT_BUZZER, false);
    actuadores_poner(ACT_MOTOR, false);
    if(usa_leds){
        senal_ble_reponer();
    }
    if(nivel == BAT_AGOTADA){
        bajo_consumo_entrar();               // terminó el aviso de "agotada": todo lo que no hace falta se apaga
    }
}

/** Aplica el paso actual (respetando los interruptores de CONF) y programa el siguiente. */
static void aplicar(void){
    const paso_t *p = &patron[idx];
    actuadores_poner(ACT_BUZZER, p->buzzer && menu_buzzer_habilitado());
    actuadores_poner(ACT_MOTOR,  p->motor  && menu_vibra_habilitado());
    if(usa_leds){
        actuadores_poner(ACT_LEDS, p->leds);
    }
    if(add_alarm_in_ms(p->ms, paso_cb, NULL, true) < 0){
        terminar();                          // sin alarma libre no se puede seguir: se corta el patrón
    }
}

static void arrancar(const paso_t *p, uint8_t n, bool leds){
    patron = p;
    usa_leds = leds;
    n_patron = n;
    idx = 0;
    activa = true;
    aplicar();
}

/** Nivel según la carga. Sin batería conectada (USB) no hay nada que avisar. */
static bat_nivel_t nivel_de(void){
    if(!ina_valida() || (ina_mv() < BAT_AUSENTE_MV) || (bateria_pct() == BATERIA_DESCONOCIDA)){
        return BAT_NORMAL;
    }
    if((bateria_pct() == 0u) || bateria_critica()){
        return BAT_AGOTADA;
    }
    if(bateria_pct() <= BAT_AVISO_CRITICA_PCT){
        return BAT_CRITICA;
    }
    if(bateria_pct() <= BAT_AVISO_BAJA_PCT){
        return BAT_BAJA;
    }
    return BAT_NORMAL;
}

/** En bajo consumo: la batería se recuperó (pilas cargadas o cambiadas) o ya no hay batería (USB). */
static bool recuperada(void){
    if(ina_valida() && (ina_mv() < BAT_AUSENTE_MV)){
        return true;
    }
    return (bateria_pct() != BATERIA_DESCONOCIDA) && (bateria_pct() >= BAT_SALIDA_PCT);
}

void alerta_bat_revisar(void){
    if(bajo_consumo_activo()){
        if(recuperada()){
            bajo_consumo_salir();
        }
        return;
    }
    bat_nivel_t nuevo = nivel_de();
    bat_nivel_t antes = nivel;
    if(nuevo == antes){
        return;
    }
    nivel = nuevo;
    if((nuevo < antes) || activa){
        return;                              // subió (pilas nuevas) o ya suena otro patrón: no se avisa
    }
    switch(nuevo){
    case BAT_BAJA:
        arrancar(P_BAJA, N_PASOS(P_BAJA), false);
        break;
    case BAT_CRITICA:
        arrancar(P_CRITICA, N_PASOS(P_CRITICA), true);
        break;
    case BAT_AGOTADA:
        arrancar(P_AGOTADA, N_PASOS(P_AGOTADA), false);
        break;
    default:
        break;
    }
}

void alerta_lanzar(alerta_t a){
    if(activa || bajo_consumo_activo()){
        return;
    }
    switch(a){
    case ALERTA_ESTRES:
        arrancar(P_ESTRES, N_PASOS(P_ESTRES), false);
        break;
    case ALERTA_BLE_CONECTA:
        arrancar(P_BLE_CONECTA, N_PASOS(P_BLE_CONECTA), false);
        break;
    case ALERTA_BLE_DESCONECTA:
        arrancar(P_BLE_DESCONECTA, N_PASOS(P_BLE_DESCONECTA), false);
        break;
    case ALERTA_SENSOR:
        arrancar(P_SENSOR, N_PASOS(P_SENSOR), false);
        break;
    case ALERTA_QUIETO:
        arrancar(P_QUIETO, N_PASOS(P_QUIETO), false);
        break;
    default:
        break;
    }
}

void alerta_bat_paso(void){
    if(!activa){
        return;
    }
    idx++;
    if(idx >= n_patron){
        terminar();
        return;
    }
    aplicar();
}

bool alerta_bat_activa(void){
    return activa && usa_leds;
}

bat_nivel_t alerta_bat_nivel(void){
    return nivel;
}
