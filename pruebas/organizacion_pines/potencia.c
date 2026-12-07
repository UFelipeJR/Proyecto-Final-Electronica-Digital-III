/**
 * \file    potencia.c
 * \brief   Implementación de la medición de potencia.
 */
#include "potencia.h"
#include <stdio.h>
#include <stdbool.h>
#include "config.h"
#include "energia.h"
#include "caminata/marcha.h"
#include "drivers/ina226.h"
#include "drivers/uart_log.h"
#include "pico/time.h"

/** Condiciones en las que se tomó cada resultado de la ventana. */
enum {
    COND_CAMINANDO = 1u << 0,
    COND_ACTIVO    = 1u << 1,
    COND_REPOSO    = 1u << 2
};

static uint32_t ult_lectura;     ///< Último resultado del INA226 ya usado
static bool     iniciada;        ///< Ya llegó el primer resultado (empieza la primera ventana)
static uint32_t ventana;         ///< Número de la ventana en curso
static uint32_t t_ini_ms;
static uint32_t n;               ///< Resultados en la ventana
static uint32_t condiciones;     ///< COND_* vistas en la ventana
static int64_t  suma_uw;
static int64_t  suma_ua;
static int64_t  suma_mv;
static int32_t  min_uw;
static int32_t  max_uw;

static char     linea[LOG_LINEA_MAX];
static bool     pendiente;       ///< `linea` espera a que el DMA del registro quede libre

#if POTENCIA_LOG_MUESTRAS
static char     linea_m[LOG_LINEA_MAX];
#endif

/** Reinicia los acumuladores y empieza una ventana de medición en `ahora_ms`. */
static void nueva_ventana(uint32_t ahora_ms){
    t_ini_ms    = ahora_ms;
    n           = 0;
    condiciones = 0;
    suma_uw     = 0;
    suma_ua     = 0;
    suma_mv     = 0;
    min_uw      = INT32_MAX;
    max_uw      = INT32_MIN;
}

void potencia_init(void){
    ult_lectura = 0;
    iniciada    = false;
    ventana     = 0;
    nueva_ventana(0);
    snprintf(linea, sizeof(linea),
             "POT,ventana,estado,dur_ms,n,P_med_uW,P_min_uW,P_max_uW,I_med_uA,V_med_mV\n");
    pendiente = true;
}

/** Nombre del estado de la ventana: una sola condición, o MIXTA si hubo varias. */
static const char *nombre_estado(void){
    if(condiciones == COND_CAMINANDO){
        return "CAMINANDO";
    }
    if(condiciones == COND_ACTIVO){
        return "ACTIVO";
    }
    if(condiciones == COND_REPOSO){
        return "REPOSO";
    }
    return "MIXTA";
}

/** Cierra la ventana: arma la línea CSV y empieza la siguiente. */
static void cerrar_ventana(uint32_t ahora_ms){
    snprintf(linea, sizeof(linea), "POT,%lu,%s,%lu,%lu,%ld,%ld,%ld,%ld,%ld\n",
             (unsigned long)ventana, nombre_estado(), (unsigned long)(ahora_ms - t_ini_ms), (unsigned long)n,
             (long)(suma_uw / (int64_t)n), (long)min_uw, (long)max_uw,
             (long)(suma_ua / (int64_t)n), (long)(suma_mv / (int64_t)n));
    pendiente = true;
    ventana++;
    nueva_ventana(ahora_ms);
}

void potencia_paso(void){
    if(pendiente && uart_log_enviar(linea)){
        pendiente = false;                       // el DMA estaba libre y ya salió
    }

    uint32_t lectura = ina_lecturas();
    if(lectura == ult_lectura){
        return;                                  // no hay resultado nuevo
    }
    ult_lectura = lectura;

    uint32_t ahora = to_ms_since_boot(get_absolute_time());
    if(!iniciada){
        iniciada = true;
        nueva_ventana(ahora);                    // la primera ventana empieza con el primer resultado
    }

    int32_t  ua = ina_ua();
    uint32_t mv = ina_mv();
    int32_t  uw = (int32_t)(((int64_t)mv * ua) / 1000);      // mV x uA / 1000 = uW

    if(energia_en_reposo()){
        condiciones |= COND_REPOSO;
    }
    else if(marcha_caminando()){
        condiciones |= COND_CAMINANDO;
    }
    else{
        condiciones |= COND_ACTIVO;
    }

    n++;
    suma_uw += uw;
    suma_ua += ua;
    suma_mv += mv;
    if(uw < min_uw){
        min_uw = uw;
    }
    if(uw > max_uw){
        max_uw = uw;
    }

#if POTENCIA_LOG_MUESTRAS
    if(!pendiente){
        snprintf(linea_m, sizeof(linea_m), "MUESTRA,%lu,%lu,%ld,%ld\n",
                 (unsigned long)ahora, (unsigned long)mv, (long)ua, (long)uw);
        uart_log_enviar(linea_m);                // si el DMA está ocupado, esta muestra no se registra
    }
#endif

    if((ahora - t_ini_ms) >= (POTENCIA_VENTANA_S * 1000u) && !pendiente){
        cerrar_ventana(ahora);
        if(uart_log_enviar(linea)){
            pendiente = false;
        }
    }
}
