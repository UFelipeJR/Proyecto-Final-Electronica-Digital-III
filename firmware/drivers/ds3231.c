/**
 * \file    ds3231.c
 * \brief   DS3231: una transaccion lee los 7 registros de hora (BCD) desde el 0x00.
 */
#include "ds3231.h"
#include <stddef.h>
#include "i2c_irq.h"
#include "eventos.h"
#include "config.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"

#define REG_CONTROL   0x0Eu
#define CONTROL_1HZ   0x00u    ///< INTCN = 0 (SQW como onda cuadrada), RS = 00 (1 Hz), alarmas apagadas

static uint8_t    lec[7];
static bool       ocupado;
static bool       conectado;
static bool       verificada;     ///< Ya se comparó la hora del reloj con la de compilación
static rtc_hora_t hora;
static uint32_t   errores;

/** ISR de SQW: reconoce el flanco de bajada (uno por segundo) y avisa. No lee nada. */
static void sqw_irq(void){
    uint32_t ev = gpio_get_irq_event_mask(RTC_SQW_PIN);
    if(ev == 0){
        return;                         // la interrupción era de otro pin
    }
    gpio_acknowledge_irq(RTC_SQW_PIN, ev);
    eventos_publicar(EV_TICK_1S);
}

static uint8_t bcd(uint8_t v){
    return (uint8_t)(((v >> 4) * 10u) + (v & 0x0Fu));
}

static uint8_t a_bcd(uint8_t v){
    return (uint8_t)(((v / 10u) << 4) | (v % 10u));
}

uint8_t ds3231_dias_del_mes(uint16_t anio, uint8_t mes){
    static const uint8_t dias[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool bisiesto = (((anio % 4u) == 0u) && ((anio % 100u) != 0u)) || ((anio % 400u) == 0u);
    if((mes < 1u) || (mes > 12u)){
        return 31u;
    }
    return (uint8_t)((mes == 2u && bisiesto) ? 29u : dias[mes - 1u]);
}

/** Día de la semana para el registro 0x03 del DS3231: 1 = lunes ... 7 = domingo (Sakamoto, sin ciclos). */
static uint8_t dia_semana_rtc(uint16_t anio, uint8_t mes, uint8_t dia){
    static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    uint16_t a = (mes < 3u) ? (uint16_t)(anio - 1u) : anio;
    uint16_t d = (uint16_t)((a + a / 4u - a / 100u + a / 400u + t[(mes - 1u) % 12u] + dia) % 7u);   // 0 = domingo
    return (uint8_t)((d == 0u) ? 7u : d);
}

/** Clave que ordena fechas: una hora anterior da un número menor. */
static uint32_t clave(uint16_t anio, uint8_t mes, uint8_t dia, uint8_t hh, uint8_t mm){
    return ((((uint32_t)anio * 12u + mes) * 31u + dia) * 24u + hh) * 60u + mm;
}

bool ds3231_ajustar(const rtc_hora_t *h){
    if((h->mes < 1u) || (h->mes > 12u) || (h->dia < 1u) || (h->dia > ds3231_dias_del_mes(h->anio, h->mes)) ||
       (h->hora > 23u) || (h->minuto > 59u) || (h->segundo > 59u) || (h->anio < 2000u) || (h->anio > 2099u)){
        errores++;
        return false;
    }
    i2c_trans_t t = { .bus = 1, .dir = RTC_ADDR, .n_esc = 8, .n_lec = 0, .lec = NULL, .fin = NULL, .ctx = 0 };
    t.esc[0] = 0x00;                                         // primer registro: segundos
    t.esc[1] = a_bcd(h->segundo);
    t.esc[2] = a_bcd(h->minuto);
    t.esc[3] = a_bcd(h->hora);                               // formato 24 h (bit 6 en 0)
    t.esc[4] = dia_semana_rtc(h->anio, h->mes, h->dia);
    t.esc[5] = a_bcd(h->dia);
    t.esc[6] = a_bcd(h->mes);                                // bit 7 (siglo) en 0
    t.esc[7] = a_bcd((uint8_t)(h->anio - 2000u));
    if(!i2c_irq_encolar(&t)){
        errores++;
        return false;
    }
    hora = *h;                                               // la pantalla ya ve la hora nueva sin esperar al próximo segundo
    conectado = true;
    return true;
}

static void fin_hora(void *ctx, i2c_resultado_t r){
    (void)ctx;
    ocupado = false;
    if(r != I2C_OK){
        conectado = false;
        errores++;
        return;
    }
    hora.segundo = bcd(lec[0] & 0x7Fu);
    hora.minuto  = bcd(lec[1] & 0x7Fu);
    hora.hora    = bcd(lec[2] & 0x3Fu);       // formato 24 h
    hora.dia     = bcd(lec[4] & 0x3Fu);
    hora.mes     = bcd(lec[5] & 0x1Fu);
    hora.anio    = (uint16_t)(2000u + bcd(lec[6]));
    conectado = true;
    if(!verificada){
        verificada = true;
        if(clave(hora.anio, hora.mes, hora.dia, hora.hora, hora.minuto) <
           clave(RTC_BUILD_ANIO, RTC_BUILD_MES, RTC_BUILD_DIA, RTC_BUILD_HORA, RTC_BUILD_MIN)){
            rtc_hora_t b = { .hora = RTC_BUILD_HORA, .minuto = RTC_BUILD_MIN, .segundo = 0,
                             .dia = RTC_BUILD_DIA, .mes = RTC_BUILD_MES, .anio = RTC_BUILD_ANIO };
            ds3231_ajustar(&b);
        }
    }
}

void ds3231_iniciar(void){
    i2c_trans_t t = { .bus = 1, .dir = RTC_ADDR, .n_esc = 2, .esc = { REG_CONTROL, CONTROL_1HZ },
                      .n_lec = 0, .lec = NULL, .fin = NULL, .ctx = 0 };
    if(!i2c_irq_encolar(&t)){
        errores++;
    }
    gpio_init(RTC_SQW_PIN);
    gpio_set_dir(RTC_SQW_PIN, GPIO_IN);
    gpio_pull_up(RTC_SQW_PIN);                       // SQW es de colector abierto
    gpio_add_raw_irq_handler_masked(RTC_SQW_MASK, sqw_irq);
    gpio_set_irq_enabled(RTC_SQW_PIN, GPIO_IRQ_EDGE_FALL, true);
    irq_set_enabled(IO_IRQ_BANK0, true);
}

void ds3231_paso(uint32_t ev){
    if((ev & EV_TICK_1S) && !ocupado){
        ocupado = true;
        i2c_trans_t t = { .bus = 1, .dir = RTC_ADDR, .n_esc = 1, .esc = { 0x00 },
                          .n_lec = 7, .lec = lec, .fin = fin_hora, .ctx = 0 };
        if(!i2c_irq_encolar(&t)){
            ocupado = false;
            errores++;
        }
    }
}

bool       ds3231_conectado(void){ return conectado; }
rtc_hora_t ds3231_hora(void)     { return hora; }
uint32_t   ds3231_errores(void)  { return errores; }
