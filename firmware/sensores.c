/**
 * \file    sensores.c
 * \brief   Puente entre los drivers, el modelo de estrés y los datos de la interfaz.
 */
#include <stdio.h>
#include <math.h>
#include "sensores.h"
#include "config.h"
#include "datos.h"
#include "eventos.h"
#include "fisio.h"
#include "movimiento.h"
#include "spo2.h"
#include "drivers/giro.h"
#include "bateria.h"
#include "pico/time.h"
#include "caminata/pasos.h"
#include "caminata/marcha.h"
#include "drivers/bmi160.h"
#include "drivers/ina226.h"
#include "drivers/max30102.h"
#include "drivers/mlx90614.h"
#include "drivers/ds3231.h"
#include "drivers/gsr.h"
#include "drivers/actuadores.h"
#include "senal_ble.h"
#include "alerta_bat.h"
#include "trama.h"
#include "bajo_consumo.h"

void sensores_pasos(void){
    if(pasos_procesar()){
        marcha_paso(pasos_ultimo_ms());
        datos.pasos = (uint16_t)marcha_total();
        eventos_publicar(EV_DATOS);
    }
}

static uint32_t ult_ir, ult_rojo;       ///< Últimas muestras infrarroja y roja (para el panel de validación)
static bool     hay_ir;
static uint32_t giros, pulsos;          ///< Clics y pulsaciones del encoder desde el arranque

void sensores_giro(void){
    giros++;
}

void sensores_pulso(void){
    pulsos++;
}

void sensores_max(void){
    uint32_t rojo, ir;
    if(max30102_muestra(&rojo, &ir)){
        ult_ir = ir;
        ult_rojo = rojo;
        hay_ir = true;
        fisio_ppg(ir);
        spo2_muestra(rojo, ir);
    }
}

void sensores_gsr(void){
    if(gsr_paso()){
        uint16_t cuentas = gsr_filtrado();
        fisio_eda(gsr_conductancia_us(cuentas), gsr_contacto(cuentas));
    }
}

void sensores_bateria(void){
    bateria_paso();
    alerta_bat_revisar();
    eventos_publicar(EV_DATOS);
}

/** Día de la semana (0 = lunes) con el algoritmo de Sakamoto, sin ciclos. */
static uint8_t dia_semana(uint16_t anio, uint8_t mes, uint8_t dia){
    static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    uint16_t a = (mes < 3u) ? (uint16_t)(anio - 1u) : anio;
    uint16_t d = (uint16_t)((a + a / 4u - a / 100u + a / 400u + t[(mes - 1u) % 12u] + dia) % 7u);   // 0 = domingo
    return (uint8_t)((d + 6u) % 7u);
}

static void copiar_reloj(void){
    datos.rtc_ok = ds3231_conectado() ? 1u : 0u;
    if(!datos.rtc_ok){
        return;
    }
    rtc_hora_t h = ds3231_hora();
    datos.hora = h.hora;
    datos.minuto = h.minuto;
    datos.dia = h.dia;
    datos.mes = h.mes;
    datos.anio = (uint8_t)(h.anio % 100u);
    datos.dia_sem = dia_semana(h.anio, h.mes, h.dia);
}

static void copiar_bateria(void){
    if(!ina_valida()){
        return;
    }
    int32_t ma = ina_ma();
    uint32_t mv = ina_mv();
    datos.volt = (uint16_t)mv;
    datos.corr = (uint16_t)((ma < 0) ? 0 : ma);
    datos.pot = (uint16_t)((mv * (uint32_t)datos.corr) / 1000u);
    datos.bateria = (bateria_pct() == BATERIA_DESCONOCIDA) ? 0u : bateria_pct();
}

static void copiar_cuerpo(void){
    datos.temp = mlx_conectado() ? (uint16_t)((mlx_objeto_cc() + 5) / 10) : DATO_ND;
    if(!movimiento_confiable()){          // el movimiento del brazo estropea el PPG y el GSR
        datos.pulso = DATO_ND;
        datos.spo2 = DATO_ND;
        datos.gsr = DATO_ND;
        datos.estres = ESTRES_NADA;
        return;
    }
    datos.pulso = (fisio_bpm() != 0u) ? fisio_bpm() : DATO_ND;
    datos.spo2 = (spo2_porcentaje() != 0u) ? spo2_porcentaje() : DATO_ND;
    datos.gsr = fisio_eda_valida() ? (uint16_t)(fisio_eda_us() * 10.0f + 0.5f) : DATO_ND;
    datos.estres = fisio_estres();
}

static void copiar_movimiento(void){
    datos.imu_ok = (imu_estado() == IMU_LISTA) ? 1u : 0u;
    float g = sqrtf((float)pasos_magnitud() / 8192.0f);          // 8192 equivale a 1 g al cuadrado
    datos.acel = datos.imu_ok ? (uint16_t)(g * 10.0f + 0.5f) : DATO_ND;
    datos.giro = giro_valido() ? (uint16_t)((giro_dps() > 9999.0f) ? 9999.0f : (giro_dps() + 0.5f)) : DATO_ND;
    datos.pasos = (uint16_t)marcha_total();
    datos.actividad = (uint8_t)movimiento_estado();
}

/** Sensores que responden ahora: bit0 INA226, 1 IMU, 2 MAX30102, 3 MLX90614, 4 DS3231, 5 GSR. */
static uint8_t sensores_mascara(void){
    return (uint8_t)(((ina_valida() && (ina_estado() != INA_FALLO)) ? 0x01u : 0u)
                   | ((imu_estado() == IMU_LISTA) ? 0x02u : 0u)
                   | ((max30102_estado() == MAX_LISTO) ? 0x04u : 0u)
                   | (mlx_conectado() ? 0x08u : 0u)
                   | (ds3231_conectado() ? 0x10u : 0u)
                   | (gsr_valido() ? 0x20u : 0u));
}

static uint8_t  buenos;           ///< Sensores que ya respondieron y no se han dado por perdidos
static uint8_t  sin_respuesta_s;  ///< Segundos seguidos con algún sensor sin responder
static uint16_t espera_estres_s;  ///< Descanso que falta para otro aviso de estrés
static uint8_t  espera_quieto_s;  ///< Descanso que falta para otro aviso de "quédate quieto"
static bool     estres_antes;

/** Avisos de cada segundo: sensor caído, estrés y movimiento con el dedo puesto; deja listo el texto de la pantalla de inicio. */
static void revisar_alertas(void){
    uint8_t m = sensores_mascara();
    buenos |= m;
    if((buenos & (uint8_t)~m) != 0u){
        if(sin_respuesta_s < 255u){
            sin_respuesta_s++;
        }
    }
    else{
        sin_respuesta_s = 0;
    }
    bool sensor_caido = (sin_respuesta_s >= ALERTA_SENSOR_S);
    if(sin_respuesta_s == ALERTA_SENSOR_S){
        alerta_lanzar(ALERTA_SENSOR);
        buenos &= m;                          // ya se avisó de esos: si vuelven y se caen otra vez, se avisa de nuevo
    }

    bool estres_ahora = (datos.estres > 0);
    if(espera_estres_s > 0u){
        espera_estres_s--;
    }
    if(estres_ahora && !estres_antes && (espera_estres_s == 0u)){
        alerta_lanzar(ALERTA_ESTRES);
        espera_estres_s = ALERTA_ESTRES_ESPERA_S;
    }
    estres_antes = estres_ahora;

    if(espera_quieto_s > 0u){
        espera_quieto_s--;
    }
    bool dedo = hay_ir && (ult_ir >= MAX_IR_DEDO);
    if(movimiento_nuevo_brusco() && dedo && (espera_quieto_s == 0u)){
        alerta_lanzar(ALERTA_QUIETO);
        espera_quieto_s = ALERTA_QUIETO_ESPERA_S;
    }

    if(alerta_bat_nivel() != BAT_NORMAL){
        datos.aviso = 3u;
    }
    else if(sensor_caido){
        datos.aviso = 2u;
    }
    else if(!movimiento_confiable()){
        datos.aviso = 1u;
    }
    else{
        datos.aviso = 0u;
    }
}

void sensores_segundo(void){
    marcha_actualizar(to_ms_since_boot(get_absolute_time()));
    if(bajo_consumo_activo()){            // solo hora y batería; la pantalla está apagada
        copiar_reloj();
        copiar_bateria();
        return;
    }
    movimiento_segundo();
    if(!movimiento_confiable()){
        fisio_descartar_segmento();
    }
    fisio_segundo();
    copiar_reloj();
    copiar_bateria();
    copiar_cuerpo();
    copiar_movimiento();
    revisar_alertas();
    eventos_publicar(EV_DATOS);
}

/* ---------------- Panel de validación ---------------- */
/** Centésimas de grado a texto con un decimal ("33.4"). */
static void grados(char *dst, size_t n, int32_t cc){
    int32_t a = (cc < 0) ? -cc : cc;
    snprintf(dst, n, "%s%ld.%ld", (cc < 0) ? "-" : "", (long)(a / 100), (long)((a % 100) / 10));
}

static const char *onoff(actuador_t a){
    return actuadores_encendido(a) ? "ON" : "--";
}

bool sensores_fila(uint8_t fila, char *dst, size_t n){
    char a[12], b[12];
    dst[0] = '\0';
    switch(fila){
    case 0:
        if(!ina_valida() || (ina_estado() == INA_FALLO)){
            return false;
        }
        snprintf(dst, n, "%lu.%02luV %ldMA", (unsigned long)(ina_mv() / 1000u), (unsigned long)((ina_mv() % 1000u) / 10u), (long)ina_ma());
        return true;
    case 1:
        if(imu_estado() != IMU_LISTA){
            return false;
        }
        if(giro_valido()){
            snprintf(dst, n, "A%.2fG G%u P%lu", sqrtf((float)pasos_magnitud() / 8192.0f), (unsigned)(giro_dps() + 0.5f), (unsigned long)marcha_total());
        }
        else{
            snprintf(dst, n, "A%.2fG G-- P%lu", sqrtf((float)pasos_magnitud() / 8192.0f), (unsigned long)marcha_total());
        }
        return true;
    case 2:
        if((max30102_estado() != MAX_LISTO) || !hay_ir){
            return false;
        }
        snprintf(dst, n, "IR %lu R %lu", (unsigned long)ult_ir, (unsigned long)ult_rojo);
        return true;
    case 3:
        if(!mlx_conectado()){
            return false;
        }
        grados(a, sizeof a, mlx_objeto_cc());
        grados(b, sizeof b, mlx_ambiente_cc());
        snprintf(dst, n, "OBJ %s AMB %s", a, b);
        return true;
    case 4: {
        if(!ds3231_conectado()){
            return false;
        }
        rtc_hora_t h = ds3231_hora();
        snprintf(dst, n, "%02u:%02u:%02u %02u/%02u/%02u", (unsigned)h.hora, (unsigned)h.minuto, (unsigned)h.segundo,
                 (unsigned)h.dia, (unsigned)h.mes, (unsigned)(h.anio % 100u));
        return true;
    }
    case 5:
        if(!gsr_valido()){
            return false;
        }
        snprintf(dst, n, "%u %.2fUS%s", (unsigned)gsr_filtrado(), fisio_eda_us(), fisio_eda_valida() ? "" : " SIN PIEL");
        return true;
    case 6:
        snprintf(dst, n, "GIROS %lu PUL %lu", (unsigned long)giros, (unsigned long)pulsos);
        return true;
    case 7:
        snprintf(dst, n, "LED %s MOT %s BUZ %s", onoff(ACT_LEDS), onoff(ACT_MOTOR), onoff(ACT_BUZZER));
        return true;
    case 9:
        if(senal_ble_estado() == BLE_APAGADO){
            snprintf(dst, n, "APAGADO (CONF)");
        }
        else{
            snprintf(dst, n, "%s", (senal_ble_estado() == BLE_EMPAREJADO) ? "EMPAREJADO" : "EMPAREJANDO");
        }
        return true;
    case 8: {
        if((max30102_estado() != MAX_LISTO) || !hay_ir){
            return false;
        }
        if(spo2_porcentaje() != 0u){
            snprintf(a, sizeof a, "%u%%", (unsigned)spo2_porcentaje());
        }
        else{
            snprintf(a, sizeof a, "--");
        }
        if(fisio_bpm() != 0u){
            snprintf(b, sizeof b, "%u", (unsigned)fisio_bpm());
        }
        else{
            snprintf(b, sizeof b, "--");
        }
        snprintf(dst, n, "SPO2 %s BPM %s", a, b);
        return true;
    }
    default:
        return false;
    }
}

void sensores_estres_texto(char *dst, size_t n){
    float pulsos30, rango, media, z;
    int8_t clase = fisio_estres();
    fisio_ultimas(&pulsos30, &rango, &media, &z);
    snprintf(dst, n, "ESTRES %s P%.0f R%.2f M%.1f Z%.1f", (clase > 0) ? "SI" : ((clase < 0) ? "NO" : "--"),
             pulsos30, rango, media, z);
}

/* ---------------- Trama de telemetría ---------------- */
size_t sensores_trama(char *dst, size_t n){
    trama_extra_t x;
    x.amb_ok = mlx_conectado();
    x.amb_cc = mlx_ambiente_cc();
    x.segundo = ds3231_conectado() ? ds3231_hora().segundo : 0u;
    x.sensores = sensores_mascara();
    return trama_armar(&datos, &x, dst, n);
}
