/**
 * \file    panel.c
 * \brief   Panel de prueba. Maquina de estados sin bucles: cada llamada a panel_paso() dibuja UN texto.
 *
 * Etapas: fondo negro -> titulo -> etiquetas (una vez) -> rondas de estado+valor de cada fila.
 * Entre rondas espera EV_PANEL (cada PANEL_REFRESCO_MS). Los textos viven en buffers estaticos
 * porque el driver los lee por DMA despues de volver.
 */
#include "panel.h"
#include <stdio.h>
#include <stdlib.h>
#include "pico/time.h"
#include "config.h"
#include "eventos.h"
#include "drivers/ili9488.h"
#include "drivers/ina226.h"
#include "drivers/max30102.h"
#include "drivers/mlx90614.h"
#include "drivers/ds3231.h"
#include "drivers/gsr.h"
#include "drivers/hc08.h"
#include "drivers/actuadores.h"

#define PANEL_REFRESCO_MS   250u
#define X_ETQ    12u
#define X_ESTADO (X_ETQ + 10u * 12u)
#define X_VALOR  (X_ESTADO + 6u * 12u)
#define Y_TITULO 8u
#define Y_FILA0  56u
#define Y_PASO   28u
#define ANCHO_VALOR 21u

typedef enum { FILA_INA, FILA_IMU, FILA_MAX, FILA_MLX, FILA_RTC, FILA_GSR, FILA_BLE, FILA_ENC, FILA_ACT, N_FILAS } fila_t;

static const char *const etiquetas[N_FILAS] = {
    "INA226", "BMI160", "MAX30102", "MLX90614", "DS3231", "GSR", "HC-08", "ENCODER", "ACTUAD."
};

typedef enum { ET_FONDO, ET_TITULO, ET_ETIQUETAS, ET_RONDA, ET_ESPERA } etapa_t;

static etapa_t  etapa = ET_FONDO;
static uint8_t  fila;                  ///< fila en curso (etiquetas o ronda)
static bool     escribe_valor;         ///< en ronda: false = toca el estado, true = toca el valor
static bool     refresco;              ///< lo pone la alarma; main lo consume en panel_paso()

static char     txt_estado[N_FILAS][8];
static char     txt_valor[N_FILAS][ANCHO_VALOR + 4];
static bool     fila_ok[N_FILAS];

/* Datos que entrega main */
static uint32_t max_rojo, max_ir;
static bool     max_hay;
static imu_muestra_t imu_ult;
static bool     imu_hay;
static int32_t  enc_pos;
static uint32_t enc_pulsos;
static uint8_t  sel_act;                 ///< actuador seleccionado con el encoder

/* ---------------- Alarmas ---------------- */
static bool tick_cb(repeating_timer_t *rt){
    (void)rt;
    eventos_publicar(EV_TICK_1S);
    return true;
}

static bool refresco_cb(repeating_timer_t *rt){
    (void)rt;
    refresco = true;
    eventos_publicar(EV_PANEL);
    return true;
}

static repeating_timer_t timer_tick, timer_refresco;

void panel_iniciar(void){
    add_repeating_timer_ms(1000, tick_cb, NULL, &timer_tick);
    add_repeating_timer_ms((int32_t)PANEL_REFRESCO_MS, refresco_cb, NULL, &timer_refresco);
    refresco = true;
    eventos_publicar(EV_TICK_1S);          // primera lectura de MLX y DS3231 sin esperar 1 s
}

void panel_max(uint32_t rojo, uint32_t ir){ max_rojo = rojo; max_ir = ir; max_hay = true; }
void panel_imu(const imu_muestra_t *m){ imu_ult = *m; imu_hay = true; }
void panel_encoder_paso(int8_t paso){
    enc_pos += paso;
    sel_act = (uint8_t)((sel_act + ACT_N + (paso > 0 ? 1 : ACT_N - 1)) % ACT_N);   // gira entre los tres
}
void panel_encoder_pulso(void){
    enc_pulsos++;
    actuadores_alternar((actuador_t)sel_act);
    printf("ACT %u %s\n", (unsigned)sel_act, actuadores_encendido((actuador_t)sel_act) ? "ON" : "OFF");
}

/* ---------------- Texto de cada fila ---------------- */
static void signo_cc(char *dst, size_t n, int32_t cc){
    int32_t a = (cc < 0) ? -cc : cc;
    snprintf(dst, n, "%s%ld.%02ld", (cc < 0) ? "-" : "", (long)(a / 100), (long)(a % 100));
}

/** Arma estado y valor de la fila, ya rellenados con espacios hasta su ancho fijo. */
static void armar(uint8_t f){
    char tmp[40];
    char a[12], b[12];
    bool ok = false;
    tmp[0] = '\0';

    switch(f){
    case FILA_INA:
        ok = (ina_estado() != INA_FALLO) && ina_valida();
        if(ok){
            uint32_t mv = ina_mv();
            snprintf(tmp, sizeof tmp, "%lu.%02lu V %ld MA", (unsigned long)(mv / 1000u),
                     (unsigned long)((mv % 1000u) / 10u), (long)ina_ma());
        }
        break;
    case FILA_IMU:
        ok = (imu_estado() == IMU_LISTA) && imu_hay;
        if(ok){
            snprintf(tmp, sizeof tmp, "X%+d Y%+d Z%+d", (int)imu_ult.x, (int)imu_ult.y, (int)imu_ult.z);
        }
        break;
    case FILA_MAX:
        ok = (max30102_estado() == MAX_LISTO) && max_hay;
        if(ok){
            snprintf(tmp, sizeof tmp, "R%lu I%lu %s", (unsigned long)max_rojo, (unsigned long)max_ir,
                     (max_ir > 50000u) ? "DEDO" : "");
        }
        break;
    case FILA_MLX:
        ok = mlx_conectado();
        if(ok){
            signo_cc(a, sizeof a, mlx_objeto_cc());
            signo_cc(b, sizeof b, mlx_ambiente_cc());
            snprintf(tmp, sizeof tmp, "OBJ %s AMB %s", a, b);
        }
        break;
    case FILA_RTC:
        ok = ds3231_conectado();
        if(ok){
            rtc_hora_t h = ds3231_hora();
            snprintf(tmp, sizeof tmp, "%02u:%02u:%02u %02u/%02u/%04u", (unsigned)h.hora, (unsigned)h.minuto,
                     (unsigned)h.segundo, (unsigned)h.dia, (unsigned)h.mes, (unsigned)h.anio);
        }
        break;
    case FILA_GSR:
        ok = gsr_valido();
        if(ok){
            snprintf(tmp, sizeof tmp, "RAW %u %lu MV", (unsigned)gsr_filtrado(), (unsigned long)gsr_mv());
        }
        break;
    case FILA_BLE:
        ok = hc08_presente();
        if(ok){
            if(hc08_conectado()){
                snprintf(tmp, sizeof tmp, "CON RX:%.14s", hc08_recientes() + 9);
            }
            else{
                snprintf(tmp, sizeof tmp, "LIBRE RX%lu TX%lu", (unsigned long)hc08_rx_bytes(),
                         (unsigned long)hc08_tx_mensajes());
            }
        }
        break;
    case FILA_ACT:
        ok = true;
        snprintf(tmp, sizeof tmp, "%cLED:%s%cBUZ:%s%cMOT:%s",
                 (sel_act == ACT_LEDS)   ? '>' : ' ', actuadores_encendido(ACT_LEDS)   ? "ON" : "--",
                 (sel_act == ACT_BUZZER) ? '>' : ' ', actuadores_encendido(ACT_BUZZER) ? "ON" : "--",
                 (sel_act == ACT_MOTOR)  ? '>' : ' ', actuadores_encendido(ACT_MOTOR)  ? "ON" : "--");
        break;
    default:   /* FILA_ENC: el encoder es del propio panel, siempre presente */
        ok = true;
        snprintf(tmp, sizeof tmp, "POS %+ld PUL %lu", (long)enc_pos, (unsigned long)enc_pulsos);
        break;
    }

    fila_ok[f] = ok;
    snprintf(txt_estado[f], sizeof txt_estado[f], "%-5s", ok ? "OK" : "N/D");
    snprintf(txt_valor[f], sizeof txt_valor[f], "%-*.*s", (int)ANCHO_VALOR, (int)ANCHO_VALOR, ok ? tmp : "");
}

/* ---------------- Dibujo ---------------- */
void panel_paso(void){
    if(ili9488_estado() != LCD_LISTO){
        return;                                   // el siguiente EV_PANTALLA_FIN / EV_LCD_TIMER vuelve a llamar
    }

    switch(etapa){
    case ET_FONDO:
        if(ili9488_rellenar_gris(0, 0, 480, 320, 0)){
            etapa = ET_TITULO;
        }
        break;

    case ET_TITULO:
        if(ili9488_texto(X_ETQ, Y_TITULO, &FUENTE_TIT, "PANEL DE SENSORES")){
            etapa = ET_ETIQUETAS;
            fila = 0;
        }
        break;

    case ET_ETIQUETAS:
        if(ili9488_texto(X_ETQ, (uint16_t)(Y_FILA0 + fila * Y_PASO), &FUENTE_ETQ, etiquetas[fila])){
            fila++;
            if(fila >= N_FILAS){
                fila = 0;
                escribe_valor = false;
                etapa = ET_RONDA;
                armar(0);
            }
        }
        break;

    case ET_RONDA: {
        const fuente_t *f = fila_ok[fila] ? &FUENTE_VAL : &FUENTE_ERR;
        bool enviado;
        if(!escribe_valor){
            enviado = ili9488_texto(X_ESTADO, (uint16_t)(Y_FILA0 + fila * Y_PASO), f, txt_estado[fila]);
        }
        else{
            enviado = ili9488_texto(X_VALOR, (uint16_t)(Y_FILA0 + fila * Y_PASO), &FUENTE_VAL, txt_valor[fila]);
        }
        if(enviado){
            if(!escribe_valor){
                escribe_valor = true;
            }
            else{
                escribe_valor = false;
                fila++;
                if(fila >= N_FILAS){
                    fila = 0;
                    etapa = ET_ESPERA;
                }
                else{
                    armar(fila);
                }
            }
        }
        break;
    }

    default:  /* ET_ESPERA */
        if(refresco){
            refresco = false;
            etapa = ET_RONDA;
            fila = 0;
            escribe_valor = false;
            armar(0);
        }
        break;
    }
}
