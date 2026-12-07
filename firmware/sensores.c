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
#include "spo2.h"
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
    datos.pulso = (fisio_bpm() != 0u) ? fisio_bpm() : DATO_ND;
    datos.spo2 = (spo2_porcentaje() != 0u) ? spo2_porcentaje() : DATO_ND;
    datos.gsr = fisio_eda_valida() ? (uint16_t)(fisio_eda_us() * 10.0f + 0.5f) : DATO_ND;
    datos.estres = fisio_estres();
}

static void copiar_movimiento(void){
    datos.imu_ok = (imu_estado() == IMU_LISTA) ? 1u : 0u;
    float g = sqrtf((float)pasos_magnitud() / 8192.0f);          // 8192 equivale a 1 g al cuadrado
    datos.acel = datos.imu_ok ? (uint16_t)(g * 10.0f + 0.5f) : DATO_ND;
    datos.pasos = (uint16_t)marcha_total();
}

#if MODO_DEPURACION
static void registrar_estres(void){
    float pulsos, rango, media, score;
    fisio_ultimas(&pulsos, &rango, &media, &score);
    printf("ESTRES clase=%d pulsos=%.0f rango=%.3f media=%.3f z=%.3f | bpm=%u eda=%.2f contacto=%d\n",
           (int)fisio_estres(), pulsos, rango, media, score, (unsigned)fisio_bpm(), fisio_eda_us(), (int)fisio_eda_valida());
}
#endif

void sensores_segundo(void){
    marcha_actualizar(to_ms_since_boot(get_absolute_time()));
    if(fisio_segundo()){
#if MODO_DEPURACION
        registrar_estres();
#endif
    }
    copiar_reloj();
    copiar_bateria();
    copiar_cuerpo();
    copiar_movimiento();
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
        snprintf(dst, n, "A%.2fG PASOS %lu", sqrtf((float)pasos_magnitud() / 8192.0f), (unsigned long)marcha_total());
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
