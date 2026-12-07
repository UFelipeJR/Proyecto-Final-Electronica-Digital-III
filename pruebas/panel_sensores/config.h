/**
 * \file    config.h
 * \brief   Pines y parámetros de configuración de CalCamino.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------------- Encoder KY-040 ---------------- */
#define ENC_CLK_PIN                 10u   ///< GPIO conectado a CLK
#define ENC_DT_PIN                  11u   ///< GPIO conectado a DT (debe ser el siguiente a CLK)
#define ENC_SW_PIN                  12u   ///< GPIO conectado al pulsador (inicia/termina la sesión)

/// Máscara con los dos pines de cuadratura (rotación)
#define ENC_MASK_ROT                ((1u << ENC_CLK_PIN) | (1u << ENC_DT_PIN))   ///< Máscara de los pines de rotación
#define ENC_TRANSICIONES_POR_CLIC   4     ///< Transiciones válidas que forman un "clic"
#define ENC_SENTIDO                 1     ///< Poner -1 si el giro sale invertido
#define ENC_MASK_SW                 (1u << ENC_SW_PIN)   ///< Máscara del pulsador
#define ENC_REBOTE_MS               20u                  ///< Tiempo de antirrebote del pulsador

/* ---------------- Bus I2C0 (BMI160 + INA226) ---------------- */
#define I2C_SDA_PIN         4u   ///< GPIO de SDA
#define I2C_SCL_PIN         5u   ///< GPIO de SCL
#define I2C_MASK            ((1u << I2C_SDA_PIN) | (1u << I2C_SCL_PIN))   ///< Máscara de los pines del bus
#define I2C_FREC_HZ         400000u    ///< Frecuencia del bus (si hay errores, bajar a 100000)
#define I2C_FREC_REPOSO_HZ  100000u    ///< Frecuencia del bus con el reloj bajo (a 12 MHz no hay margen para 400 kHz)
/* ---------------- Bus I2C1 (MLX90614 + DS3231 + EEPROM) ---------------- */
#define I2C1_SDA_PIN        2u
#define I2C1_SCL_PIN        3u
#define I2C1_FREC_HZ        100000u

#define I2C_TIMEOUT_MS      50u        ///< Plazo de una transacción; pasado este tiempo se aborta con I2C_ERROR
#define FALLO_REINTENTO_MS  1000u      ///< Si la IMU o el INA226 fallan, se vuelve a configurar pasado este tiempo


/* ---------------- IMU BMI160 ---------------- */
#define IMU_ADDR        0x69u   ///< Dirección I2C de 7 bits del BMI160 (SDO a 3.3 V -> 0x69)
#define IMU_INT_PIN     6u   ///< GPIO conectado a INT1
#define IMU_INT_MASK    (1u << IMU_INT_PIN)   ///< Máscara del pin INT1
#define IMU_FRAMES_WM   8u      ///< Muestras que acumula la FIFO antes de avisar
#define IMU_TIEMPO_ARRANQUE_MS   20u  ///< Espera tras pasar a modo normal (típico 3.8 ms; en suspensión el sensor ignora escrituras, así que se deja margen)
#define IMU_INTENTOS_MAX   5u    ///< Reenvíos de CMD si el acelerómetro no pasa a modo normal
#define IMU_REINTENTO_MS   20u   ///< Si INT1 avisó antes de tiempo, se vuelve a mirar en una muestra
#define IMU_WATCHDOG_MS    1000u ///< Si con la IMU lista no llega ningún lote en este tiempo, se reconfigura

/* ---------------- INA226 (batería) ---------------- */
#define INA_ADDR            0x45u   ///< A0 y A1 a VCC (A1=1, A0=1 -> 0x45)
#define INA_PERIODO_MS      250u    ///< Cada cuánto se pregunta si hay un resultado nuevo (cada uno tarda ~1.13 s)
#define INA_SHUNT_MOHM      100u    ///< Resistencia del shunt en miliohmios (0.1 ohm)

/* ---------------- Batería: 3 celdas NiMH en serie ---------------- */
#define BAT_CELDAS          3u      ///< Celdas en serie
#define BAT_RINT_MOHM       150u    ///< Resistencia interna del paquete (estimada; se calibra con dV/dI)
#define BAT_FILTRO_SHIFT    3u      ///< Suavizado de la tensión: peso 1/8 por lectura (~8 s a 1 lectura/s)
#define BAT_SUBIDA_PCT      10u     ///< El % solo sube si la estimación supera lo mostrado en esto (pilas nuevas)
#define BAT_CORTE_MV_CELDA  1000u   ///< Por debajo de esta tensión por celda se apaga el equipo (protege las NiMH)
#define BAT_CORTE_LECTURAS  10u     ///< Lecturas seguidas por debajo del corte para confirmarlo (~1 s cada una)
#define BAT_AUSENTE_MV      1500u   ///< Si el paquete mide menos que esto se toma como "sin batería" y no se corta
#define APAGADO_AVISO_MS    4000u   ///< Cuánto se muestra "BATERIA BAJA" antes de apagar

/* ---------------- Display ILI9488 (SPI0) ---------------- */
#define LCD_SPI            spi0   ///< Instancia de SPI del display
#define LCD_FREC_HZ        20000000u   ///< Frecuencia del SPI (se sube si todo funciona)
#define LCD_CS_PIN         17u   ///< Chip select
#define LCD_SCK_PIN        18u   ///< Reloj SPI
#define LCD_MOSI_PIN       19u   ///< Datos SPI
#define LCD_DC_PIN         20u         ///< 0 = comando, 1 = dato
#define LCD_RST_PIN        21u   ///< Reset del panel
#define LCD_ANCHO          480u        ///< Horizontal: 480 x 320
#define LCD_ALTO           320u   ///< Alto en píxeles
#define LCD_BL_PIN         22u         ///< Luz de fondo (a través de un transistor)
#define LCD_BL_ENCENDIDA   0u          ///< Nivel del pin que enciende la luz de fondo (PNP en el lado alto: 0 enciende)
#define LCD_MADCTL         0x28u       ///< Orientacion: 0x28 horizontal; 0xE8 = girada 180 grados. Los valores 0x68 y 0xA8 salen en espejo

/* ---------------- Sesión y parámetros del usuario ---------------- */
#define PESO_MIN_KG             30u    ///< Peso mínimo que se puede configurar
#define PESO_MAX_KG             200u   ///< Peso máximo que se puede configurar
#define PESO_INICIAL_KG         70u    ///< Peso con el que arranca la configuración
#define ESTATURA_MIN_CM         120u   ///< Estatura mínima que se puede configurar
#define ESTATURA_MAX_CM         220u   ///< Estatura máxima que se puede configurar
#define ESTATURA_INICIAL_CM     170u   ///< Estatura con la que arranca la configuración
/* Modelo de gasto calórico (ver caminata/sesion.c):
 *   longitud de paso = 0.415 x estatura
 *   kcal netas       = 0.0005 x peso[kg] x distancia[m]   (ACSM, caminata en plano, sin el término de reposo) */
#define PASO_X1000_ESTATURA     415u   ///< Longitud de paso / estatura, por 1000 (0.415)
#define KCAL_X1E4_POR_KG_M      5u     ///< kcal por kg y por metro, por 10000 (0.0005)

/* ---------------- Depuración ---------------- */
#define MODO_DEPURACION       1u       ///< 1 = muestra voltaje y corriente y manda mensajes por USB (pruebas); 0 = versión final

/* ---------------- Marcha y reposo ---------------- */
#define MARCHA_PASOS_CONFIRMA     4u       ///< Pasos seguidos para dar por iniciada una caminata
#define MARCHA_INTERVALO_MAX_MS   2000u    ///< Si entre dos pasos pasa más que esto, la marcha se cortó
#define REPOSO_INACTIVIDAD_MS     60000u   ///< Tiempo sin caminar (desde el fin de la marcha) para entrar en reposo
#define REPOSO_RELOJ_BAJO         1u       ///< 1 = en reposo el reloj del sistema baja a 12 MHz; 0 = solo WFI (para comparar el consumo)
#define REPOSO_CONSULTA_MS        15000u   ///< Si el usuario despierta la pantalla, cuánto queda encendida sin tocar nada

/* ---------------- Registro serie y medición de potencia ---------------- */
#define LOG_UART                uart0   ///< UART del registro serie
#define LOG_TX_PIN              0u         ///< GP0 = TX de UART0 (al RX de un adaptador USB-serie; GND común)
#define LOG_BAUD                115200u   ///< Velocidad del registro serie (baudios)
#define LOG_LINEA_MAX           160u       ///< Bytes máximos de una línea de registro (con el fin de línea)
#define POTENCIA_VENTANA_S      180u       ///< Duración de cada ventana de potencia (el enunciado pide 3 min o más)
#define POTENCIA_LOG_MUESTRAS   0          ///< 1 = además de cada ventana, una línea por cada resultado del INA226

/* ---------------- Detector de pasos ---------------- */
#define PASOS_FILTRO_SHIFT     2      ///< Suavizado: promedia con peso 1/4 (más alto = más suave)
#define PASOS_BASE_SHIFT       6      ///< Seguimiento de la gravedad: peso 1/64 (~0.1 Hz)
#define PASOS_UMBRAL_SUBIDA    1000   ///< Pico mínimo para contar un paso (≈ 0.12 g)
#define PASOS_UMBRAL_BAJADA    400    ///< Debe bajar de aquí para armar el siguiente (≈ 0.05 g)
#define PASOS_REFRACTARIO      10     ///< Muestras mínimas entre pasos (10 a 50 Hz = 200 ms)

#define PASOS_DEBUG            MODO_DEPURACION   ///< 1 = imprime la señal de cada muestra (solo para ajustar el detector)


#endif

/* ---------------- HC-08 (BLE) en UART1 ---------------- */
#define BLE_UART            uart1
#define BLE_TX_PIN          8u          ///< TX de la Pico -> RX del HC-08
#define BLE_RX_PIN          9u          ///< RX de la Pico <- TX del HC-08
#define BLE_STATE_PIN       26u         ///< STATE: alto = conectado
#define BLE_STATE_MASK      (1u << BLE_STATE_PIN)
#define BLE_BAUD            9600u

/* ---------------- GSR: CJMCU-6701 (ADC MCP3201) en SPI1 ---------------- */
#define GSR_SPI             spi1
#define GSR_CS_PIN          13u         ///< CS manejado como GPIO
#define GSR_SCK_PIN         14u
#define GSR_MISO_PIN        28u
#define GSR_FREC_HZ         800000u
#define GSR_MUESTRAS_HZ     60u         ///< 12 muestras de la ventana = notch exacto de 60 Hz
#define GSR_VREF_MV         3300u       ///< Referencia del MCP3201

/* ---------------- Actuadores (cada uno con un NPN, carga a 5 V) ---------------- */
#define ACT_LED_PIN         0u          ///< 3 LEDs en paralelo (cada uno con su resistencia)
#define ACT_BUZ_PIN         1u          ///< Buzzer (PWM0 B)
#define ACT_MOT_PIN         27u         ///< Motor vibrador (PWM5 B)
#define MOTOR_PWM_HZ        25000u
#define MOTOR_DUTY_PCT      60u         ///< 60 % de 5 V = 3 V promedio (motor de 3 V). Subir si es de 5 V
#define BUZZER_ACTIVO       0u          ///< 1 = buzzer activo (nivel fijo); 0 = pasivo (tono por PWM)
#define BUZZER_TONO_HZ      2000u
