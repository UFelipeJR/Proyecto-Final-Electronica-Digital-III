/**
 * \file    ili9488.c
 * \brief   Implementación del driver del display ILI9488 (SPI0 + DMA).
 */
#include "ili9488.h"
#include "config.h"
#include "eventos.h"
#include "interfaz/colores.h"
#include "hardware/spi.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "pico/time.h"

#define CMD_CASET   0x2Au   ///< Columnas de la ventana
#define CMD_PASET   0x2Bu   ///< Filas de la ventana
#define CMD_RAMWR   0x2Cu   ///< Escribir píxeles
#define SPI_VACIADO_US  5u  ///< Margen para que el SPI vacíe su FIFO (9 bytes a 20 MHz = 3.6 us)

/** Un comando de la secuencia de arranque. */
typedef struct {
    uint8_t cmd;
    uint8_t n;              ///< Cuántos argumentos lleva
    uint8_t args[15];
    uint8_t espera_ms;      ///< Espera después de enviarlo (0 = ninguna)
} lcd_cmd_t;

/** Secuencia de arranque habitual del ILI9488 en modo SPI, 18 bits por píxel. */
static const lcd_cmd_t tabla_ini[] = {
    {0xE0, 15, {0x00,0x03,0x09,0x08,0x16,0x0A,0x3F,0x78,0x4C,0x09,0x0A,0x08,0x16,0x1A,0x0F}, 0}, // gamma +
    {0xE1, 15, {0x00,0x16,0x19,0x03,0x0F,0x05,0x32,0x45,0x46,0x04,0x0E,0x0D,0x35,0x37,0x0F}, 0}, // gamma -
    {0xC0,  2, {0x17,0x15}, 0},                 // potencia 1
    {0xC1,  1, {0x41}, 0},                      // potencia 2
    {0xC5,  3, {0x00,0x12,0x80}, 0},            // VCOM
    {0x36,  1, {LCD_MADCTL}, 0},                // MADCTL: orientación y orden BGR (ver config.h)
    {0x3A,  1, {0x66}, 0},                      // COLMOD: 18 bits por píxel
    {0xB0,  1, {0x80}, 0},                      // modo de interfaz
    {0xB1,  1, {0xA0}, 0},                      // frecuencia de cuadro
    {0xB4,  1, {0x02}, 0},                      // inversión de columnas
    {0xB6,  2, {0x02,0x02}, 0},                 // control de función
    {0xE9,  1, {0x00}, 0},                      // 24 bits en el bus de datos
    {0xF7,  4, {0xA9,0x51,0x2C,0x82}, 0},       // ajuste del convertidor
    {0x11,  0, {0}, 120},                       // salir de reposo (pide 120 ms)
    {0x29,  0, {0}, 0},                         // encender el panel
};

/** Apagar el panel y entrar en reposo. La memoria de imagen se conserva. */
static const lcd_cmd_t tabla_dormir[] = {
    {0x28,  0, {0}, 0},                         // apagar el panel
    {0x10,  0, {0}, 5},                         // entrar en reposo (pide 5 ms)
};

/** Salir de reposo y encender el panel: vuelve con la misma imagen que tenía. */
static const lcd_cmd_t tabla_despertar[] = {
    {0x11,  0, {0}, 120},                       // salir de reposo (pide 120 ms)
    {0x29,  0, {0}, 0},                         // encender el panel
};

#define N_FILAS(t)   ((uint8_t)(sizeof(t) / sizeof((t)[0])))

typedef enum { TX_LIBRE, TX_CMD, TX_DATOS, TX_VACIA } tx_fase_t;

typedef enum {
    F_NADA,
    F_RST0, F_RST1, F_RST2,                  // pulso de reset por hardware
    F_INI, F_INI_ESP,                        // tabla de arranque y su espera
    F_REG_CASET, F_REG_PASET, F_REG_RAMWR    // relleno de una región
} fase_t;

static lcd_estado_t estado = LCD_APAGADO;
static fase_t       fase   = F_NADA;
static const lcd_cmd_t *tabla;               ///< Secuencia de comandos en curso
static uint8_t      n_tabla;                 ///< Filas de esa secuencia
static uint8_t      idx_ini;                 ///< Fila de la tabla que se envía
static lcd_estado_t estado_final;            ///< Estado al terminar la secuencia

static tx_fase_t       tx_fase = TX_LIBRE;
static const uint8_t  *tx_datos;             ///< Origen del DMA
static uint32_t        tx_n;                 ///< Bytes de datos del trabajo en curso
static bool            tx_repetir;           ///< true = repetir siempre el mismo byte
static uint32_t        tx_restante;          ///< Bytes que faltan tras el trozo en curso (relleno de color)
static uint32_t        tx_ciclo;             ///< Tamaño de cada trozo del relleno de color
static uint            canal_dma;

static uint8_t  col[4];                      ///< Argumentos de CASET (x inicial y final)
static uint8_t  fil[4];                      ///< Argumentos de PASET (y inicial y final)
static uint8_t  gris_val;                    ///< Byte que se repite en el relleno
static uint32_t relleno_bytes;               ///< Bytes del relleno (3 por píxel)

static const uint8_t *reg_datos;             ///< Origen de los píxeles de la región
static bool           reg_repetir;           ///< true = un solo byte repetido (relleno)
static uint32_t       reg_ciclo;             ///< != 0: el origen es un patrón de ese tamaño que se repite por trozos

static const fuente_t *txt_fuente;           ///< Fuente del texto en curso
static const char     *txt_cad;              ///< Próximo carácter por dibujar (NULL = sin texto)
static uint16_t        txt_x, txt_y;         ///< Dónde va el próximo carácter

/** true si el SPI todavía está desplazando bits. */
static bool spi_ocupado(void){
    return (spi_get_hw(LCD_SPI)->sr & SPI_SSPSR_BSY_BITS) != 0;
}

/** ISR del DMA: solo avisa al loop. */
static void dma_irq(void){
    if(dma_hw->ints0 & (1u << canal_dma)){
        dma_hw->ints0 = 1u << canal_dma;     // se reconoce
        eventos_publicar(EV_PANTALLA_FIN);
    }
}

/** Callback de las esperas (corre en ISR): solo avisa. No se repite. */
static int64_t alarma_cb(alarm_id_t id, void *user_data){
    (void)id; (void)user_data;
    eventos_publicar(EV_LCD_TIMER);
    return 0;
}

/** Pide un aviso (EV_LCD_TIMER) dentro de `ms`; si no hay alarma disponible, el driver pasa a LCD_FALLO. */
static void espera(uint32_t ms){
    if(add_alarm_in_ms(ms, alarma_cb, NULL, true) < 0){
        estado = LCD_FALLO;
    }
}

/** Callback de la alarma corta: el SPI ya debió vaciar su FIFO. Solo avisa. */
static int64_t alarma_spi_cb(alarm_id_t id, void *user_data){
    (void)id; (void)user_data;
    eventos_publicar(EV_PANTALLA_FIN);
    return 0;
}

/** Pide un aviso (EV_PANTALLA_FIN) dentro de SPI_VACIADO_US para volver a mirar si el SPI terminó. */
static void revisar_spi_luego(void){
    if(add_alarm_in_us(SPI_VACIADO_US, alarma_spi_cb, NULL, true) < 0){
        estado = LCD_FALLO;
    }
}

/** Arranca el DMA con los datos del trabajo actual. */
static void dma_arrancar(void){
    dma_channel_config c = dma_channel_get_default_config(canal_dma);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(LCD_SPI, true));
    channel_config_set_read_increment(&c, !tx_repetir);
    channel_config_set_write_increment(&c, false);
    dma_channel_configure(canal_dma, &c, &spi_get_hw(LCD_SPI)->dr, tx_datos, tx_n, true);
}

/** Empieza un trabajo: comando + `n` bytes de datos (o el mismo byte repetido `n` veces). */
static void tx_iniciar(uint8_t cmd, const uint8_t *datos, uint32_t n, bool repetir){
    tx_datos   = datos;
    tx_n       = n;
    tx_repetir = repetir;
    tx_restante = 0;
    gpio_put(LCD_CS_PIN, 0);
    gpio_put(LCD_DC_PIN, 0);                 // lo que sigue es un comando
    spi_get_hw(LCD_SPI)->dr = cmd;           // un byte cabe en la FIFO: no espera
    tx_fase = TX_CMD;
    revisar_spi_luego();                     // el comando sale en menos de 1 us: se vuelve a mirar
}

/** Si el trabajo es mayor que `ciclo`, lo parte en trozos de ese tamaño que se leen siempre del mismo origen. */
static void tx_trocear(uint32_t ciclo){
    if(ciclo != 0 && tx_n > ciclo){
        tx_ciclo    = ciclo;
        tx_restante = tx_n - ciclo;
        tx_n        = ciclo;
    }
}

/** Avanza el trabajo en curso. Devuelve true cuando terminó por completo. */
static bool tx_paso(void){
    if(tx_fase == TX_CMD){
        if(spi_ocupado()){
            revisar_spi_luego();                 // todavía sale el comando: se vuelve a mirar
            return false;
        }
        if(tx_n == 0){
            gpio_put(LCD_CS_PIN, 1);
            tx_fase = TX_LIBRE;                  // era un comando sin datos
            return true;
        }
        gpio_put(LCD_DC_PIN, 1);                 // ahora van datos
        tx_fase = TX_DATOS;
        dma_arrancar();
        return false;
    }
    if(tx_fase == TX_DATOS){
        if(dma_channel_is_busy(canal_dma)){
            return false;                        // aviso de otra cosa: sigue el DMA
        }
        if(tx_restante != 0){                    // quedan trozos del relleno: se lanza el siguiente
            tx_n = (tx_restante > tx_ciclo) ? tx_ciclo : tx_restante;
            tx_restante -= tx_n;
            dma_arrancar();
            return false;
        }
        tx_fase = TX_VACIA;                      // el DMA terminó: falta que el SPI vacíe su FIFO
    }
    if(tx_fase == TX_VACIA){
        if(spi_ocupado()){
            revisar_spi_luego();
            return false;
        }
        gpio_put(LCD_CS_PIN, 1);
        tx_fase = TX_LIBRE;
        return true;
    }
    return false;
}

/** Envía la fila actual de la secuencia. */
static void lanzar_ini(void){
    const lcd_cmd_t *f = &tabla[idx_ini];
    tx_iniciar(f->cmd, f->args, f->n, false);
}

/** Empieza a enviar una secuencia de comandos; al terminar el driver queda en `fin`. */
static void secuencia(const lcd_cmd_t *t, uint8_t n, lcd_estado_t fin){
    tabla        = t;
    n_tabla      = n;
    estado_final = fin;
    idx_ini      = 0;
    fase         = F_INI;
    lanzar_ini();
}

/* ---------------- Luz de fondo (PWM) ---------------- */
#define LUZ_WRAP   999u                  ///< Cuenta máxima: 1000 pasos de brillo

static uint8_t luz_pct = 100u;           ///< Brillo elegido, en porcentaje
static bool    luz_on  = false;          ///< La luz está encendida (el panel está listo)

/** Pone en el PWM el nivel que corresponde al estado de la luz. */
static void luz_aplicar(void){
    uint16_t nivel = luz_on ? (uint16_t)(((uint32_t)luz_pct * (LUZ_WRAP + 1u)) / 100u) : 0u;
    pwm_set_gpio_level(LCD_BL_PIN, nivel);
}

/** Deja el PWM de la luz corriendo con la luz apagada. La salida se invierte porque el PNP enciende con nivel bajo. */
static void luz_iniciar(void){
    uint slice = pwm_gpio_to_slice_num(LCD_BL_PIN);
    pwm_config cfg = pwm_get_default_config();
    pwm_config_set_clkdiv(&cfg, (float)clock_get_hz(clk_sys) / ((float)LCD_BL_PWM_HZ * (float)(LUZ_WRAP + 1u)));
    pwm_config_set_wrap(&cfg, LUZ_WRAP);
    pwm_config_set_output_polarity(&cfg, LCD_BL_ENCENDIDA == 0u, false);
    pwm_init(slice, &cfg, true);
    luz_on = false;
    luz_aplicar();
    gpio_set_function(LCD_BL_PIN, GPIO_FUNC_PWM);
}

/** Enciende o apaga la luz, conservando el brillo elegido. */
static void luz_poner(bool encendida){
    luz_on = encendida;
    luz_aplicar();
}

void ili9488_brillo(uint8_t pct){
    luz_pct = (pct > 100u) ? 100u : ((pct < 5u) ? 5u : pct);
    luz_aplicar();
}

/** Pasa a la siguiente fila de la secuencia, o la termina. */
static void siguiente_ini(void){
    idx_ini++;
    if(idx_ini < n_tabla){
        fase = F_INI;
        lanzar_ini();
    }
    else{
        fase = F_NADA;
        estado = estado_final;
        if(estado == LCD_LISTO){
            luz_poner(true);                           // la luz se enciende con el panel ya listo
        }
    }
}

/** Prepara y lanza una región (ventana + píxeles). No comprueba el estado del driver. */
static bool iniciar_region(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto){
    if(ancho == 0 || alto == 0 || (uint32_t)x + ancho > LCD_ANCHO || (uint32_t)y + alto > LCD_ALTO){
        return false;
    }
    uint16_t x2 = (uint16_t)(x + ancho - 1u);
    uint16_t y2 = (uint16_t)(y + alto - 1u);
    col[0] = (uint8_t)(x >> 8);  col[1] = (uint8_t)x;  col[2] = (uint8_t)(x2 >> 8);  col[3] = (uint8_t)x2;
    fil[0] = (uint8_t)(y >> 8);  fil[1] = (uint8_t)y;  fil[2] = (uint8_t)(y2 >> 8);  fil[3] = (uint8_t)y2;
    relleno_bytes = (uint32_t)ancho * alto * 3u;      // 3 bytes por píxel

    estado = LCD_OCUPADO;
    fase   = F_REG_CASET;
    tx_iniciar(CMD_CASET, col, 4, false);
    return true;
}

/** Dibuja el carácter al que apunta txt_cad y avanza el puntero y la posición. */
static bool glifo_siguiente(void){
    uint32_t tam = (uint32_t)txt_fuente->ancho * txt_fuente->alto * 3u;
    reg_datos   = txt_fuente->datos + (uint32_t)txt_fuente->indice[((uint8_t)*txt_cad) & 0x7Fu] * tam;
    reg_repetir = false;
    reg_ciclo   = 0;
    uint16_t x  = txt_x;
    txt_x   = (uint16_t)(txt_x + txt_fuente->ancho);
    txt_cad++;
    return iniciar_region(x, txt_y, txt_fuente->ancho, txt_fuente->alto);
}

/** Terminó un trabajo: decide qué sigue según la fase. */
static void trabajo_terminado(void){
    if(fase == F_INI){
        if(tabla[idx_ini].espera_ms != 0){
            fase = F_INI_ESP;
            espera(tabla[idx_ini].espera_ms);
        }
        else{
            siguiente_ini();
        }
    }
    else if(fase == F_REG_CASET){
        fase = F_REG_PASET;
        tx_iniciar(CMD_PASET, fil, 4, false);
    }
    else if(fase == F_REG_PASET){
        fase = F_REG_RAMWR;
        tx_iniciar(CMD_RAMWR, reg_datos, relleno_bytes, reg_repetir);
        tx_trocear(reg_ciclo);
    }
    else if(fase == F_REG_RAMWR){
        if(txt_cad != NULL && *txt_cad != '\0' && glifo_siguiente()){
            return;                              // sigue con el próximo carácter
        }
        txt_cad = NULL;                          // se acabó el texto (o no cabía)
        fase = F_NADA;
        estado = LCD_LISTO;
    }
}

void ili9488_iniciar(void){
    spi_init(LCD_SPI, LCD_FREC_HZ);
    spi_set_format(LCD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(LCD_SCK_PIN,  GPIO_FUNC_SPI);
    gpio_set_function(LCD_MOSI_PIN, GPIO_FUNC_SPI);

    gpio_init(LCD_CS_PIN);  gpio_set_dir(LCD_CS_PIN,  GPIO_OUT);  gpio_put(LCD_CS_PIN, 1);
    gpio_init(LCD_DC_PIN);  gpio_set_dir(LCD_DC_PIN,  GPIO_OUT);  gpio_put(LCD_DC_PIN, 0);
    gpio_init(LCD_RST_PIN); gpio_set_dir(LCD_RST_PIN, GPIO_OUT);  gpio_put(LCD_RST_PIN, 1);
    luz_iniciar();                                   // PWM de la luz de fondo, apagada

    canal_dma = dma_claim_unused_channel(true);
    dma_channel_set_irq0_enabled(canal_dma, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq);
    irq_set_enabled(DMA_IRQ_0, true);

    estado = LCD_INICIANDO;
    fase   = F_RST0;                         // reset: alto 5 ms, bajo 10 ms, alto 120 ms
    espera(5);
}

void ili9488_paso(uint32_t ev){
    if(estado == LCD_FALLO){
        return;
    }
    if(ev & EV_LCD_TIMER){
        if(fase == F_RST0){
            gpio_put(LCD_RST_PIN, 0);
            fase = F_RST1;
            espera(10);
        }
        else if(fase == F_RST1){
            gpio_put(LCD_RST_PIN, 1);
            fase = F_RST2;
            espera(120);
        }
        else if(fase == F_RST2){
            secuencia(tabla_ini, N_FILAS(tabla_ini), LCD_LISTO);
        }
        else if(fase == F_INI_ESP){
            siguiente_ini();
        }
    }
    if((ev & EV_PANTALLA_FIN) && tx_paso()){
        trabajo_terminado();
    }
}

bool ili9488_dormir(void){
    if(estado != LCD_LISTO){
        return false;                            // ocupado: se vuelve a pedir en otra vuelta
    }
    luz_poner(false);                            // primero la luz, que es lo que más consume
    estado = LCD_OCUPADO;
    secuencia(tabla_dormir, N_FILAS(tabla_dormir), LCD_DORMIDO);
    return true;
}

bool ili9488_despertar(void){
    if(estado != LCD_DORMIDO){
        return false;
    }
    estado = LCD_OCUPADO;
    secuencia(tabla_despertar, N_FILAS(tabla_despertar), LCD_LISTO);
    return true;
}

lcd_estado_t ili9488_estado(void){
    return estado;
}

bool ili9488_rellenar_gris(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, uint8_t gris){
    if(estado != LCD_LISTO){
        return false;
    }
    gris_val    = gris;
    reg_datos   = &gris_val;
    reg_repetir = true;                          // un solo byte repetido
    reg_ciclo   = 0;
    txt_cad     = NULL;
    return iniciar_region(x, y, ancho, alto);
}

bool ili9488_rellenar_color(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, color_t color){
    if(estado != LCD_LISTO || color >= N_COLORES){
        return false;
    }
    reg_datos   = colores_patron[color];
    reg_repetir = false;
    reg_ciclo   = PATRON_BYTES;                  // el patrón se repite por trozos hasta cubrir la región
    txt_cad     = NULL;
    return iniciar_region(x, y, ancho, alto);
}

bool ili9488_dibujar_px(uint16_t x, uint16_t y, uint16_t ancho, uint16_t alto, const uint8_t *px){
    if(estado != LCD_LISTO || px == NULL){
        return false;
    }
    reg_datos   = px;
    reg_repetir = false;
    reg_ciclo   = 0;
    txt_cad     = NULL;
    return iniciar_region(x, y, ancho, alto);
}

bool ili9488_texto(uint16_t x, uint16_t y, const fuente_t *f, const char *s){
    if(estado != LCD_LISTO || f == NULL || s == NULL || *s == '\0'){
        return false;
    }
    txt_fuente = f;
    txt_cad    = s;
    txt_x      = x;
    txt_y      = y;
    if(!glifo_siguiente()){
        txt_cad = NULL;                          // el primer carácter ya no cabía
        return false;
    }
    return true;
}
