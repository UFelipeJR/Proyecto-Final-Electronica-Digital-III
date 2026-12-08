/**
 * \file    trama.c
 * \brief   Arma la trama de telemetría.
 */
#include <stdio.h>
#include "trama.h"

/** Agrega ",CLAVE=valor" (o ",CLAVE=-" si no hay dato). `div` y `dec` ponen el punto decimal: 365 con div 10 y dec 1 da "36.5". */
static size_t campo(char *dst, size_t n, size_t pos, const char *clave, bool hay, uint32_t v, uint32_t div, uint8_t dec){
    int w;
    if(pos >= n){
        return pos;
    }
    if(!hay){
        w = snprintf(dst + pos, n - pos, ",%s=-", clave);
    }
    else if(dec == 0u){
        w = snprintf(dst + pos, n - pos, ",%s=%lu", clave, (unsigned long)v);
    }
    else if(dec == 1u){
        w = snprintf(dst + pos, n - pos, ",%s=%lu.%lu", clave, (unsigned long)(v / div), (unsigned long)(((v % div) * 10u) / div));
    }
    else{
        w = snprintf(dst + pos, n - pos, ",%s=%lu.%02lu", clave, (unsigned long)(v / div), (unsigned long)(((v % div) * 100u) / div));
    }
    return (w < 0) ? pos : (pos + (size_t)w);
}

/** XOR de los caracteres de `texto` (largo `n`). */
static uint8_t xor_texto(const char *texto, size_t n){
    uint8_t x = 0;
    size_t i = 0;
    while(i < n){
        x ^= (uint8_t)texto[i];
        i++;
    }
    return x;
}

size_t trama_armar(const datos_t *d, const trama_extra_t *x, char *dst, size_t n){
    size_t pos = 0;
    int w = snprintf(dst, n, "$PB");
    if(w < 0){
        return 0;
    }
    pos = (size_t)w;

    uint32_t amb = (x->amb_cc > 0) ? (uint32_t)((x->amb_cc + 5) / 10) : 0u;      // décimas de grado
    bool bat = (d->volt != DATO_ND);

    pos = campo(dst, n, pos, "BPM",  d->pulso != DATO_ND, d->pulso, 1u, 0u);
    pos = campo(dst, n, pos, "SPO2", d->spo2 != DATO_ND,  d->spo2,  1u, 0u);
    pos = campo(dst, n, pos, "TEMP", d->temp != DATO_ND,  d->temp,  10u, 1u);
    pos = campo(dst, n, pos, "AMB",  x->amb_ok,           amb,      10u, 1u);
    pos = campo(dst, n, pos, "GSR",  d->gsr != DATO_ND,   d->gsr,   10u, 1u);
    pos = campo(dst, n, pos, "EST",  d->estres != 0,      (d->estres > 0) ? 1u : 0u, 1u, 0u);
    pos = campo(dst, n, pos, "ACE",  d->acel != DATO_ND,  d->acel,  10u, 1u);
    pos = campo(dst, n, pos, "GIR",  d->giro != DATO_ND,  d->giro,  1u, 0u);
    pos = campo(dst, n, pos, "PAS",  true,                d->pasos, 1u, 0u);
    pos = campo(dst, n, pos, "BAT",  bat,                 d->bateria, 1u, 0u);
    pos = campo(dst, n, pos, "V",    bat,                 d->volt,  1000u, 2u);
    pos = campo(dst, n, pos, "I",    d->corr != DATO_ND,  d->corr,  1u, 0u);
    pos = campo(dst, n, pos, "POT",  d->pot != DATO_ND,   d->pot,   1u, 0u);

    if(pos >= n){
        return 0;
    }
    if(d->rtc_ok){
        w = snprintf(dst + pos, n - pos, ",YMD=%02u%02u%02u,HMS=%02u%02u%02u",
                     (unsigned)d->anio, (unsigned)d->mes, (unsigned)d->dia,
                     (unsigned)d->hora, (unsigned)d->minuto, (unsigned)x->segundo);
    }
    else{
        w = snprintf(dst + pos, n - pos, ",YMD=-,HMS=-");
    }
    if(w < 0){
        return 0;
    }
    pos += (size_t)w;
    if(pos >= n){
        return 0;
    }
    w = snprintf(dst + pos, n - pos, ",SEN=%02X", (unsigned)x->sensores);
    if(w < 0){
        return 0;
    }
    pos += (size_t)w;
    if(pos >= n){
        return 0;
    }

    uint8_t suma = xor_texto(dst + 1, pos - 1u);      // entre '$' y '*'
    w = snprintf(dst + pos, n - pos, "*%02X\n", (unsigned)suma);
    if((w < 0) || ((size_t)w >= (n - pos))){
        return 0;
    }
    return pos + (size_t)w;
}
