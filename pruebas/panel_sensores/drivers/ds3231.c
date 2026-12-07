/**
 * \file    ds3231.c
 * \brief   DS3231: una transaccion lee los 7 registros de hora (BCD) desde el 0x00.
 */
#include "ds3231.h"
#include "i2c_irq.h"
#include "eventos.h"

static uint8_t    lec[7];
static bool       ocupado;
static bool       conectado;
static rtc_hora_t hora;
static uint32_t   errores;

static uint8_t bcd(uint8_t v){
    return (uint8_t)(((v >> 4) * 10u) + (v & 0x0Fu));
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
