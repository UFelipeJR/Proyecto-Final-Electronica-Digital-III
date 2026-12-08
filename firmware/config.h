/**
 * \file    config.h
 * \brief   Pines y parámetros de configuración del Pip-Boy.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------------- Encoder KY-040 ---------------- */
#define ENC_CLK_PIN                 10u   ///< GPIO conectado a CLK
#define ENC_DT_PIN                  11u   ///< GPIO conectado a DT (debe ser el siguiente a CLK)
#define ENC_SW_PIN                  12u   ///< GPIO conectado al pulsador
#define ENC_MASK_ROT                ((1u << ENC_CLK_PIN) | (1u << ENC_DT_PIN))   ///< Máscara de los pines de rotación
#define ENC_TRANSICIONES_POR_CLIC   4     ///< Transiciones válidas que forman un "clic"
#define ENC_SENTIDO                 1     ///< Poner -1 si el giro sale invertido
#define ENC_MASK_SW                 (1u << ENC_SW_PIN)   ///< Máscara del pulsador
#define ENC_REBOTE_MS               20u   ///< Tiempo de antirrebote del pulsador

/* ---------------- Display ILI9488 (SPI0) ---------------- */
#define LCD_SPI            spi0
#define LCD_FREC_HZ        20000000u   ///< Frecuencia del SPI
#define LCD_CS_PIN         17u
#define LCD_SCK_PIN        18u
#define LCD_MOSI_PIN       19u
#define LCD_DC_PIN         20u         ///< 0 = comando, 1 = dato
#define LCD_RST_PIN        21u
#define LCD_ANCHO          480u
#define LCD_ALTO           320u
#define LCD_BL_PIN         22u         ///< Luz de fondo (PNP en el lado alto)
#define LCD_BL_ENCENDIDA   0u          ///< Nivel del pin que enciende la luz: 0
#define LCD_BL_PWM_HZ      1000u       ///< Frecuencia del PWM de la luz de fondo (regulación de brillo)
#define LCD_MADCTL         0x28u       ///< Orientación: 0x28 horizontal; 0xE8 = girada 180 grados

/* ---------------- Interfaz ---------------- */
#define T_MENU_A_INICIO_MS    15000u   ///< Sin tocar el encoder en el menú: vuelve al inicio
#define T_INICIO_A_REPOSO_MS  10000u   ///< Sin tocar el encoder en el inicio: se duerme la pantalla
#define T_PANEL_A_INICIO_MS   60000u   ///< Sin tocar el encoder en el panel de sensores: vuelve al inicio (más largo para validar)
#define CURSOR_MS             500u     ///< Medio periodo del cursor parpadeante del menú

/* ---------------- Bus I2C0 (BMI160 + INA226 + MAX30102) ---------------- */
#define I2C_SDA_PIN         4u
#define I2C_SCL_PIN         5u
#define I2C_FREC_HZ         400000u    ///< Si hay errores, bajar a 100000
/* ---------------- Bus I2C1 (MLX90614 + DS3231) ---------------- */
#define I2C1_SDA_PIN        2u
#define I2C1_SCL_PIN        3u
#define I2C1_FREC_HZ        100000u    ///< El MLX90614 no admite más de 100 kHz
#define I2C_TIMEOUT_MS      50u        ///< Plazo de una transacción; pasado este tiempo se aborta con I2C_ERROR
#define FALLO_REINTENTO_MS  1000u      ///< Si la IMU o el INA226 fallan, se vuelve a configurar pasado este tiempo

/* ---------------- IMU BMI160 ---------------- */
#define IMU_ADDR        0x69u   ///< SDO a 3.3 V -> 0x69
#define IMU_INT_PIN     6u      ///< GPIO conectado a INT1
#define IMU_INT_MASK    (1u << IMU_INT_PIN)
#define IMU_FRAMES_WM   8u      ///< Muestras que acumula la FIFO antes de avisar
#define IMU_TIEMPO_ARRANQUE_MS   20u
#define IMU_INTENTOS_MAX   5u
#define IMU_REINTENTO_MS   20u
#define IMU_WATCHDOG_MS    1000u

/* ---------------- INA226 (batería) ---------------- */
#define INA_ADDR            0x45u   ///< A0 y A1 a VCC
#define INA_ALERT_PIN       15u     ///< ALERT (colector abierto, activo en bajo): avisa cada resultado nuevo
#define INA_ALERT_MASK      (1u << INA_ALERT_PIN)
#define INA_SHUNT_MOHM      100u    ///< Resistencia del shunt en miliohmios

/* ---------------- Batería: 3 celdas NiMH en serie ---------------- */
#define BAT_CELDAS          3u
#define BAT_RINT_MOHM       150u    ///< Resistencia interna estimada del paquete
#define BAT_FILTRO_SHIFT    3u      ///< Suavizado de la tensión: peso 1/8 por lectura
#define BAT_SUBIDA_PCT      10u     ///< El % solo sube si la estimación supera lo mostrado en esto
#define BAT_CORTE_MV_CELDA  1000u
#define BAT_CORTE_LECTURAS  10u
#define BAT_AUSENTE_MV      1500u

/* ---------------- RTC DS3231 ---------------- */
#define RTC_SQW_PIN         16u     ///< SQW (colector abierto): 1 Hz, marca cada segundo
#define RTC_SQW_MASK        (1u << RTC_SQW_PIN)

/* Hora de compilación: CMake regenera hora_build.h en cada compilación con la hora del PC. Si el reloj trae una hora
   anterior a esta, está mal y se corrige con ella; después se afina desde el menú HORA > AJUST. */
#if defined(__has_include)
#if __has_include("hora_build.h")
#include "hora_build.h"
#endif
#endif
#ifndef RTC_BUILD_ANIO
#define RTC_BUILD_ANIO      2026u
#define RTC_BUILD_MES       12u
#define RTC_BUILD_DIA       7u
#define RTC_BUILD_HORA      11u
#define RTC_BUILD_MIN       30u
#endif

/* ---------------- MAX30102 ---------------- */
#define MAX_IR_DEDO         50000u  ///< Infrarrojo mínimo para dar por apoyado el dedo (ajustar con el montaje real)

/* SpO2 (razón de razones): ajustar con el montaje real y, si se puede, calibrar contra un oxímetro */
#define SPO2_ROJO_DEDO      10000u  ///< Rojo mínimo para dar por apoyado el dedo
#define SPO2_DC_ALFA        0.005f  ///< Filtro de la componente continua (~0.08 Hz a 100 sps)
#define SPO2_AC_ALFA        0.25f   ///< Suavizado de la componente alterna (~4 Hz)
#define SPO2_ASENTAR        300u    ///< Muestras que se descartan al apoyar el dedo (3 s)
#define SPO2_VENTANA        300u    ///< Muestras por cálculo de R (3 s)
#define SPO2_PI_MIN         0.001f  ///< Perfusión mínima (AC/DC eficaz del infrarrojo) para fiarse de R
#define SPO2_R_MIN          0.2f
#define SPO2_R_MAX          1.8f
#define SPO2_A              110.0f  ///< SpO2 = A - B * R (recta genérica, sin calibrar)
#define SPO2_B              25.0f
#define SPO2_SUAVIZADO      0.3f    ///< Peso de cada ventana nueva en el valor mostrado

/* ---------------- HC-08 (BLE) ---------------- */
#define BLE_STATE_PIN       26u         ///< STATE: alto = conectado (etapa 1: solo se usa este pin)
#define BLE_STATE_MASK      (1u << BLE_STATE_PIN)
#define BLE_TX_PIN          8u          ///< TX de la Pico -> RX del HC-08 (UART1, etapa 2)
#define BLE_RX_PIN          9u          ///< RX de la Pico <- TX del HC-08 (UART1, etapa 2)
#define BLE_UART            uart1       ///< UART del HC-08
#define BLE_BAUD            9600u       ///< Velocidad de fábrica del HC-08
#define VIGILANTE_MS        1000u       ///< Cada cuánto el main alimenta el watchdog
#define WDT_MS              8000u       ///< Si pasan estos ms sin alimentarlo, el equipo se reinicia
#define LED_BLE_PARPADEO_MS 300u        ///< Medio periodo del titileo de los LEDs mientras empareja

/* ---------------- GSR: CJMCU-6701 (ADC MCP3201) en SPI1 ---------------- */
#define GSR_SPI             spi1
#define GSR_CS_PIN          13u
#define GSR_SCK_PIN         14u
#define GSR_MISO_PIN        28u
#define GSR_FREC_HZ         800000u
#define GSR_MUESTRAS_HZ     60u     ///< 12 muestras de la ventana = notch exacto de 60 Hz
#define GSR_VREF_MV         3300u   ///< Referencia del MCP3201
/* Conversión PROVISIONAL a conductancia (sin calibrar): divisor entre el riel del electrodo y una resistencia fija
 * a tierra, como en el GSR Click de MikroE (100 kohm, electrodo a 3.3 V). Calibrar con resistencias conocidas. */
#define GSR_R_FIJA_OHM      100000u
/** Relación entre la referencia del ADC y la tensión que alimenta el divisor de la piel (referencia / tensión del divisor).
 * 1.0 = son la misma (supuesto inicial). El GSR Click original usa una referencia propia (MCP1541) distinta de los 3.3 V del divisor.
 * Se mide con los electrodos en corto: K = 4095 / cuentas. Con el módulo en corto y K = 1 deben salir ~4095 cuentas. */
#define GSR_K_REF           1.0f
#define GSR_CUENTAS_MIN     20u     ///< Por debajo: sin contacto (piel casi aislada)
#define GSR_CUENTAS_MAX     4050u   ///< Por encima: saturado
#define GSR_DECIMACION      15u     ///< 60 Hz / 15 = 4 Hz, la frecuencia con la que se entrenó el modelo

/* ---------------- Actuadores (cada uno con un NPN, carga a 5 V) ---------------- */
#define ACT_LED_PIN         0u      ///< 3 LEDs en paralelo
#define ACT_BUZ_PIN         1u      ///< Buzzer (PWM0 B)
#define ACT_MOT_PIN         27u     ///< Motor vibrador (PWM5 B)
#define MOTOR_PWM_HZ        25000u
#define MOTOR_DUTY_PCT      60u     ///< 60 % de 5 V = 3 V promedio (motor de 3 V)
#define BUZZER_ACTIVO       0u      ///< 1 = buzzer activo (nivel fijo); 0 = pasivo (tono por PWM)
#define BUZZER_TONO_HZ      2000u
#define VIBRA_GIRO_MS       150u    ///< Duración del pulso del vibrador en cada clic del encoder (un minimotor tarda en arrancar; con menos casi no se siente)
#define BUZZER_PULSO_MS     80u     ///< Duración del pitido en cada pulsación

/* ---------------- Avisos de batería baja (alerta_bat.c) ---------------- */
#define BAT_AVISO_BAJA_PCT     15u     ///< Hasta este % se avisa "baja": doble pitido y vibración
#define BAT_AVISO_CRITICA_PCT  5u      ///< Hasta este % se avisa "crítica": triple pitido y destellos, sin motor
#define ALERTA_PITIDO_MS       120u    ///< Duración de cada pitido de los patrones
#define ALERTA_PAUSA_MS        100u    ///< Pausa entre pitidos
#define ALERTA_LARGO_MS        1000u   ///< Pitido largo al agotarse (el motor vibra durante la primera parte)
#define ALERTA_VIBRA_LARGA_MS  600u    ///< Vibración larga al agotarse
#define ALERTA_CORTO_MS        80u     ///< Pitido corto (Bluetooth conectado)
#define ALERTA_MEDIO_MS        300u    ///< Pitido largo (Bluetooth desconectado, sensor caído)
#define ALERTA_VIBRA_QUIETO_MS 200u    ///< Vibración de "quédate quieto"
#define ALERTA_SENSOR_S        3u      ///< Segundos seguidos sin responder para avisar que un sensor se cayó (el BMI160 se reconfigura solo y tarda menos)
#define ALERTA_ESTRES_ESPERA_S 300u    ///< Descanso entre dos avisos de estrés
#define ALERTA_QUIETO_ESPERA_S 10u     ///< Descanso entre dos avisos de "quédate quieto"
#define BAT_SALIDA_PCT         30u     ///< En bajo consumo: con este % o más (pilas cargadas o cambiadas) el equipo se reinicia. Es alto a propósito: la tensión de las NiMH rebota al quitar la carga

/* ---------------- Movimiento del brazo (giroscopio + acelerómetro, una lectura por segundo) ---------------- */
#define MOV_GIRO_DPS         80.0f   ///< Velocidad angular desde la que se considera movimiento fuerte del brazo (sin caminar), en °/s
#define MOV_GIRO_CAMINA_DPS  250.0f  ///< Lo mismo al caminar: el balanceo normal del brazo no debe contar
#define MOV_ACEL_DIN_G       0.40f   ///< Aceleración dinámica (distancia a 1 g) desde la que se considera movimiento fuerte, en g
#define MOV_ESPERA_S         3u      ///< Segundos que se mantiene "movimiento" después de la última lectura brusca

/* ---------------- Marcha y pasos ---------------- */
#define MARCHA_PASOS_CONFIRMA     4u
#define MARCHA_INTERVALO_MAX_MS   2000u
#define PASOS_FILTRO_SHIFT     2
#define PASOS_BASE_SHIFT       6
#define PASOS_UMBRAL_SUBIDA    1000
#define PASOS_UMBRAL_BAJADA    400
#define PASOS_REFRACTARIO      10
#define PASOS_DEBUG            0

/* ---------------- Detección de estrés ---------------- */
#define ESTRES_SEG_S          15u    ///< Desplazamiento de la ventana (la ventana es de 2 segmentos = 30 s)
#define ESTRES_EDA_MIN_N      48u    ///< Muestras de EDA mínimas por segmento (de 60 esperadas a 4 Hz)
#define ESTRES_PPG_ASENTAR    300u   ///< Muestras (3 s a 100 sps) que se descartan tras apoyar el dedo

#endif
