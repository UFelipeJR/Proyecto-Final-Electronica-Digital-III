/**
 * \file    gsr.c
 * \brief   Lectura del MCP3201 por SPI1 con IRQ (sin spi_read_blocking).
 */
#include "gsr.h"
#include "config.h"
#include "eventos.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "pico/time.h"

#define VENTANA   12u

static repeating_timer_t temporizador;
static volatile bool     en_curso;       ///< hay una conversion en vuelo
static volatile uint16_t trama;          ///< ultima trama de 16 bits
static volatile bool     trama_lista;
static volatile uint32_t sobrescritas;
static volatile uint32_t fallos;

/* Solo el ciclo principal toca esto */
static uint16_t ventana[VENTANA];
static uint8_t  idx;
static uint32_t suma;
static bool     cebada;
static uint16_t crudo, filtrado;
static bool     valido;
static uint8_t  cuenta_dec;                ///< Muestras filtradas desde la última entregada a 4 Hz

/** Alarma de 60 Hz (corre en IRQ): inicia la conversion y vuelve. */
static bool tick_cb(repeating_timer_t *rt){
    (void)rt;
    if(en_curso){
        fallos++;                              // la anterior no termino
        return true;
    }
    en_curso = true;
    gpio_put(GSR_CS_PIN, 0);
    busy_wait_at_least_cycles(16u);            // ~130 ns: tiempo de preparacion de CS del MCP3201
    spi_get_hw(GSR_SPI)->dr = 0;               // 16 relojes; la trama llega sola
    return true;
}

/** IRQ del SPI1: llego la palabra (timeout de recepcion). Cierra la conversion y avisa. */
static void spi_isr(void){
    spi_hw_t *hw = spi_get_hw(GSR_SPI);
    hw->icr = SPI_SSPICR_RTIC_BITS;
    if(hw->sr & SPI_SSPSR_RNE_BITS){
        uint16_t t = (uint16_t)hw->dr;
        gpio_put(GSR_CS_PIN, 1);
        if(trama_lista){
            sobrescritas++;
        }
        trama = t;
        trama_lista = true;
        en_curso = false;
        eventos_publicar(EV_GSR);
    }
}

void gsr_iniciar(void){
    spi_init(GSR_SPI, GSR_FREC_HZ);
    spi_set_format(GSR_SPI, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(GSR_SCK_PIN,  GPIO_FUNC_SPI);
    gpio_set_function(GSR_MISO_PIN, GPIO_FUNC_SPI);
    gpio_pull_up(GSR_MISO_PIN);                // sin modulo, la linea queda en 1 y la trama sale invalida
    gpio_init(GSR_CS_PIN);
    gpio_set_dir(GSR_CS_PIN, GPIO_OUT);
    gpio_put(GSR_CS_PIN, 1);

    spi_get_hw(GSR_SPI)->imsc = SPI_SSPIMSC_RTIM_BITS;
    irq_set_exclusive_handler(SPI1_IRQ, spi_isr);
    irq_set_enabled(SPI1_IRQ, true);

    add_repeating_timer_us(-(int64_t)(1000000u / GSR_MUESTRAS_HZ), tick_cb, NULL, &temporizador);
}

void gsr_detener(void){
    cancel_repeating_timer(&temporizador);
}

bool gsr_paso(void){
    uint32_t est = save_and_disable_interrupts();
    uint16_t t = trama;
    bool hay = trama_lista;
    trama_lista = false;
    restore_interrupts(est);
    if(!hay){
        return false;
    }

    /* MCP3201: [15:14] alta impedancia, [13] bit nulo = 0, [12:1] B11..B0 */
    valido = (((t >> 13) & 1u) == 0u) && (t != 0xFFFFu);
    if(!valido){
        return false;
    }
    uint16_t m = (uint16_t)((t >> 1) & 0x0FFFu);
    crudo = m;

    if(!cebada){
        cebada = true;                         // primera muestra valida: se llena la ventana con ella
        suma = (uint32_t)m * VENTANA;
        idx = 0;
        ventana[0] = m;  ventana[1] = m;  ventana[2] = m;  ventana[3] = m;
        ventana[4] = m;  ventana[5] = m;  ventana[6] = m;  ventana[7] = m;
        ventana[8] = m;  ventana[9] = m;  ventana[10] = m; ventana[11] = m;
        filtrado = m;
        return false;
    }
    suma = suma - ventana[idx] + m;
    ventana[idx] = m;
    idx = (uint8_t)((idx + 1u) % VENTANA);
    filtrado = (uint16_t)(suma / VENTANA);

    cuenta_dec++;
    if(cuenta_dec < GSR_DECIMACION){
        return false;
    }
    cuenta_dec = 0;
    return true;                               // 60 Hz / 15 = 4 Hz: toca entregar una muestra al modelo de estrés
}

/** Conductancia en microsiemens a partir de las cuentas (divisor con resistencia fija a tierra y la piel al riel). */
float gsr_conductancia_us(uint16_t cuentas){
    float x = GSR_K_REF * (float)cuentas / 4095.0f;     // fracción de la tensión del divisor que cae en la resistencia fija
    if(x > 0.999f){
        x = 0.999f;                                     // piel casi en corto: evita dividir entre cero
    }
    return (1000000.0f / (float)GSR_R_FIJA_OHM) * x / (1.0f - x);
}

bool gsr_contacto(uint16_t cuentas){
    return (cuentas >= GSR_CUENTAS_MIN) && ((GSR_K_REF * (float)cuentas) <= (float)GSR_CUENTAS_MAX);
}

bool     gsr_valido(void)       { return valido; }
uint16_t gsr_crudo(void)        { return crudo; }
uint16_t gsr_filtrado(void)     { return filtrado; }
uint32_t gsr_mv(void)           { return ((uint32_t)filtrado * GSR_VREF_MV) / 4095u; }
uint32_t gsr_sobrescritas(void) { return sobrescritas; }
uint32_t gsr_fallos(void)       { return fallos; }
