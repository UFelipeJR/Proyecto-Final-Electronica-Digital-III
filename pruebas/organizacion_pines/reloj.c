/**
 * \file    reloj.c
 * \brief   Implementación del cambio de velocidad del reloj.
 */
#include "reloj.h"
#include "config.h"
#include "drivers/i2c_irq.h"
#include "drivers/uart_log.h"
#include "pico/stdlib.h"
#include "pico/stdio_usb.h"
#include "hardware/clocks.h"
#include "hardware/pll.h"
#include "hardware/i2c.h"
#include "hardware/uart.h"

static bool bajo;       ///< true mientras clk_sys corre a la frecuencia del cristal

/** clk_peri (UART y SPI) sigue a clk_sys; se reconfigura para que el SDK conozca su frecuencia nueva. */
static void peri_sigue_sys(uint32_t hz){
    clock_configure_undivided(clk_peri, 0, CLOCKS_CLK_PERI_CTRL_AUXSRC_VALUE_CLK_SYS, hz);
}

/** Recalcula los divisores del I2C y de la UART para la frecuencia actual de sus relojes. */
static void ajustar_velocidades(uint32_t i2c_hz){
    i2c_set_baudrate(i2c0, i2c_hz);
    uart_set_baudrate(LOG_UART, LOG_BAUD);
}

/** true si no hay transferencias que un cambio de reloj pudiera dañar. */
static bool buses_quietos(void){
    return i2c_irq_inactivo() && uart_log_inactivo();
}

void reloj_bajo(void){
#if REPOSO_RELOJ_BAJO
    if(bajo || !buses_quietos() || stdio_usb_connected()){
        return;
    }
    uint32_t cristal_hz = clock_get_hz(clk_ref);
    clock_configure(clk_sys, CLOCKS_CLK_SYS_CTRL_SRC_VALUE_CLK_REF, 0, cristal_hz, cristal_hz);
    peri_sigue_sys(cristal_hz);
    pll_deinit(pll_sys);                    // sin PLL el sistema consume menos
    ajustar_velocidades(I2C_FREC_REPOSO_HZ);
    bajo = true;
#endif
}

bool reloj_normal(void){
    if(!bajo){
        return true;
    }
    if(!buses_quietos()){
        return false;
    }
    set_sys_clock_khz(SYS_CLK_KHZ, true);   // vuelve a encender el PLL y a usarlo como clk_sys
    peri_sigue_sys(SYS_CLK_HZ);             // el SDK deja clk_peri en el PLL USB; aquí se devuelve a clk_sys
    ajustar_velocidades(I2C_FREC_HZ);
    bajo = false;
    return true;
}

bool reloj_es_bajo(void){
    return bajo;
}
