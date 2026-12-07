\# Pipboy: documentación de hardware

&#x20;

Registro vivo de las conexiones y decisiones de hardware del proyecto. Se actualiza a medida que se agregan componentes. Cada cambio nuevo se anota en el historial del final.

&#x20;

Plataforma: Raspberry Pi Pico (RP2040), programada en C con el Pico SDK 2.3.1.

&#x20;

Estructura del proyecto de pruebas: `main.c`, `menu.c/.h`, `encoder.c/.h` y `figura.c/.h` (imagen del menú) en la raíz; el driver de la pantalla vive en la carpeta `ili9488/` como librería estática (`add\_library(ili9488 STATIC ...)`), con su propio `CMakeLists.txt`.

&#x20;

\---

&#x20;

\## 1. Pantalla TFT SPI 3,5" (controlador ILI9488)

&#x20;

Módulo TFT SPI 480x320 con controlador ILI9488. Se usa solo en escritura (sin touch).

&#x20;

\### Conexiones

&#x20;

| Pin del módulo | Pico | Notas |

|---|---|---|

| VCC | VBUS (pin 40) | El módulo trae regulador de 3,3 V (chip 662K) y no tiene puente de selección. Se alimenta a 5 V. |

| GND | GND | Tierra común con el Pico. |

| CS | GPIO 17 | Chip select manejado por software (SIO), no por el periférico SPI. |

| RESET | GPIO 21 | Reset por hardware. |

| DC/RS | GPIO 20 | Datos/comando. |

| SDI (MOSI) | GPIO 19 | SPI0 TX. |

| SCK | GPIO 18 | SPI0 SCK. |

| LED (backlight) | 3,3 V (pin 36) | Luz fija por ahora. El GPIO 22 queda reservado para controlarla más adelante, pero no está cableado. |

| SDO (MISO) | sin conectar | No hace falta en un driver de solo escritura. |

| T\_CLK, T\_CS, T\_DIN, T\_DO, T\_IRQ | sin conectar | Touch fuera del alcance del proyecto (la navegación es con el KY-040). |

&#x20;

\### Parámetros de software

&#x20;

| Parámetro | Valor |

|---|---|

| Periférico | SPI0 |

| Velocidad de reloj | 10 MHz (de arranque; se sube en la Fase 3) |

| Formato SPI | 8 bits, CPOL 0, CPHA 0, MSB primero |

| Formato de píxel | 18 bits (3 bytes por píxel), comando 0x3A = 0x66 |

| Orientación | Horizontal 480x320, MADCTL = 0xE8 (MY + MX + MV + BGR) |

| Coordenadas válidas | x: 0 a 479, y: 0 a 319 |

&#x20;

\### Notas de diseño

&#x20;

\- Escritura de CS, D/C, RST y backlight por máscara directa a `sio\_hw->gpio\_set` y `gpio\_clr`, sin `gpio\_put()`.

\- Sin ciclos en el loop principal: el driver es una FSM no bloqueante y cada pasada hace un paso corto.

\- Un frame completo son 460.800 bytes y no cabe en la RAM de la RP2040 (264 KB). El menú debe trabajar con regiones sucias.

\- Capa de dibujo: cola de 31 trabajos (relleno sólido, texto o imagen), paleta verde fósforo, rectángulos, líneas, contornos y texto con fuente 5x7 (hasta 24 caracteres por texto). `lcd\_draw\_idle()` indica que no hay dibujo en curso ni trabajos en cola (se usa para medir PR-03 y para decidir cuándo repintar).

\- Imágenes: `lcd\_image\_push(x, y, w, h, datos, paleta\[4])` dibuja una imagen de 2 bits por píxel (4 píxeles por byte, el primero en los bits altos) con una paleta de 4 colores, convirtiendo cada píxel mientras se envía, sin RAM extra. Los datos viven en flash.

\- Envío de píxeles: desde el rediseño del menú, cada pasada del loop manda hasta 3 bytes (un píxel completo) en lugar de 1, sin ciclos (`pixel\_byte()` encadenado). Objetivo: que el envío quede limitado por el bus y no por la CPU. Pendiente de medir en la placa.

\- Línea base de polling puro, a 10 MHz, para rellenar la pantalla completa (referencia para comparar con DMA en la Fase 3), medida cuando el envío era de 1 byte por pasada:

&#x20; - \*\*553 ms\*\* antes de que la FSM de dibujo soportara texto (pieza 4).

&#x20; - \*\*668 ms\*\* con la FSM de entonces y el loop limpio (pieza 6, medida de nuevo tras el encoder). El envío estaba limitado por la CPU, no por el bus (el límite del bus a 10 MHz es \~354 ms).

&#x20; - \*\*808 ms\*\* al medirla con un diagnóstico que leía `time\_us\_64()` en cada pasada del loop. Muestra que la velocidad de la pantalla depende del resto del trabajo del loop. Cualquier medición de baseline debe hacerse con el loop en un estado definido.

&#x20; - Hay que volver a medir la línea base con el envío de 3 bytes por pasada.

\---

&#x20;

\## 2. Encoder rotativo KY-040

&#x20;

Navegación del menú (RF-02): el giro cambia la opción resaltada y el pulsador selecciona.

&#x20;

\### Conexiones

&#x20;

| Pin del módulo | GPIO | Pin físico | Notas |

|---|---|---|---|

| CLK | GPIO 10 | 14 | Interrupción en ambos flancos (la subida solo anota la hora; la bajada decide el giro). |

| DT | GPIO 11 | 15 | Sin interrupción; se lee como nivel dentro de la ISR de CLK para decidir el sentido. |

| SW (pulsador) | GPIO 12 | 16 | Activo en bajo. Interrupción en ambos flancos (la bajada genera la pulsación; la subida solo anota la hora para el antirrebote). |

| + | 3,3 V | 36 | \*\*No alimentar a 5 V\*\*: el módulo trae pull-ups a su alimentación y esas señales llegarían a los GPIO del Pico, que no toleran 5 V. |

| GND | GND | | Tierra común. Es indispensable: el pulsador y el giro cierran contra GND dentro del módulo, y sin ese cable las tres señales se quedan en 1. |

&#x20;

\### Notas de diseño

&#x20;

\- Patrón polling + interrupciones: la ISR hace lo mínimo (decide giro horario/antihorario o pulsación y guarda un evento con su hora en un buzón circular de 16 posiciones); el loop principal consume los eventos con `enc\_pop()` y mueve la FSM del menú.

\- Decodificación: cuando CLK baja, si DT sigue alto el giro es horario; si no, antihorario. Una bajada de CLK que llega menos de 5 ms después de una subida se descarta como rebote (`ROT\_REPOSO\_US`). Constante `ENC\_INVERT` para invertir el sentido.

\- Antirrebote del pulsador: 30 ms contados desde el último flanco (bajada o subida), no desde la última pulsación aceptada. Así el rebote al soltar no genera una pulsación fantasma. Una segunda pulsación a menos de 30 ms de soltar se ignora.

\- Requisito de latencia: PR-03, menos de 200 ms entre el giro y el cambio visible en pantalla (ver sección 3).

\### Estado de la prueba

&#x20;

\- 2026-10-31: la primera prueba no mostró eventos; la causa estaba en el cableado (el GND del módulo). Tras corregirlo, el encoder respondía, pero con la primera versión de la ISR aparecían eventos falsos de sentido contrario intercalados al girar.

\- 2026-10-31: con la regla de descarte de 5 ms, la prueba por monitor serie quedó limpia: 10 eventos `CW` al girar a la derecha, 18 `CCW` a la izquierda, sin eventos contrarios, y 8 `PULSADOR`. Tiempo de atención de los eventos: entre 2 y 9 µs.

\- 2026-10-31: con el menú funcionando, el pulsador detectaba la pulsación solo a veces. Se cambió el antirrebote a contar desde el último flanco (ver notas de diseño) y el usuario confirmó que mejoró.

\---

&#x20;

\## 3. Menú (FSM) e interfaz

&#x20;

Archivos: `menu.c/.h` y `figura.c/.h`. Estética de terminal monocromática en verde fósforo sobre negro, con contenido y diseño propios (no se copian personajes ni diseños de terceros). La figura central es una ilustración que el equipo generó con IA para el proyecto.

&#x20;

\### Distribución (480x320)

&#x20;

\- Arriba, 5 pestañas con la activa entre corchetes: VITAL, MOV, PWR, HORA y CONF. Una línea las separa de la fila de subsecciones (hasta 4 por pestaña).

\- Al centro, la figura fija de 71x140 px (2 bits por píxel, 2.485 bytes en flash). Se dibuja una sola vez al arrancar.

\- A los lados de la figura, el dato de la subsección elegida (rótulo, valor y unidad).

\- Bajo la figura, 4 cajas por pestaña, una por sensor.

\- Franja inferior fija: batería (texto y barra de 10 segmentos) y hora.

\- Un cursor `\_` parpadeante a la derecha de las pestañas.

\### Pestañas y sensores (solo lo que está en el informe del proyecto)

&#x20;

| Pestaña | Subsecciones | Cajas |

|---|---|---|

| VITAL | PULSO, SPO2, TEMP, GSR | PULSO, SPO2, TEMP, GSR |

| MOV | ACEL, GIRO, PASOS | ACEL, GIRO, PASOS, IMU |

| PWR | BATER, VOLT, CORR, POT | BATERIA, VOLTAJE, CORRIENTE, POTENCIA |

| HORA | HORA, FECHA, AJUST | HORA, FECHA, AJUSTES, RTC |

| CONF | BLE, BUZZER, VIBRA, SALIR | BLUETOOTH, BUZZER, VIBRACION |

&#x20;

Los valores son de ejemplo ("72 BPM", "--"); "N/D" indica sensor o lectura no disponible (RF-14). La conexión a sensores reales está pendiente.

&#x20;

\### Navegación

&#x20;

\- Estado `M\_NAVEGAR`: el giro cambia de pestaña (circular) y el pulsador entra.

\- Estado `M\_DENTRO`: el giro cambia de subsección (entre corchetes) y el pulsador sale. En CONF el pulsador cambia el interruptor de BLE, BUZZER o VIBRA (ON/OFF); para salir se elige SALIR.

\- Interruptores consultables por el resto del programa: `menu\_ble\_habilitado()`, `menu\_buzzer\_habilitado()`, `menu\_vibra\_habilitado()` (por defecto, todos en ON). Por ahora solo cambian lo que se ve en pantalla.

\### Notas de diseño

&#x20;

\- Lógica separada del dibujo: cada pasada de `menu\_step()` procesa un evento y solo actualiza el estado lógico (`destino`, `sub\_dest`, interruptores). Un segundo paso (`repintar()`) dibuja solo cuando la cola de dibujo está libre y pinta directamente el destino final. Con giros rápidos las pestañas intermedias no se pintan. El peor caso son dos repintados seguidos.

\- Se repinta solo lo que cambia. Un cambio de pestaña encola hasta 20 trabajos (2 rótulos + 4 subsecciones + 6 textos laterales + 8 textos de cajas), `JOBS\_CAMBIO` = 20. El arranque se hace en tres fases (18, 17 y 10 trabajos) porque la cola tiene 31 espacios.

\- Los textos tienen ancho fijo (rellenos con espacios) para que el texto nuevo tape al anterior sin pintar rectángulos negros; los textos de las cajas se dibujan con el color de la caja como fondo.

\- PR-03: `menu.c` imprime por el monitor serie `PR-03: N ms (max M ms) OK|SUPERA 200 ms`, medido desde la hora en la ISR del evento más antiguo aún no pintado hasta que la cola de dibujo queda vacía.

\### Estado de la prueba

&#x20;

\- 2026-10-31, en la placa, diseño anterior (4 pestañas, sin figura): PR-03 con un repintado por evento llegó a un máximo de \*\*405 ms\*\* (supera 200 ms) con giros rápidos. Con el agrupado de giros, giros rápidos sostenidos entre 82 y 153 ms, máximo \*\*162 ms\*\*; el pulsador \~7 ms. PR-03 cumplido con ese diseño.

\- 2026-10-31, simulación en PC del diseño actual (driver y menú reales, bytes SPI reconstruidos en un framebuffer): la figura sale exacta y no se altera al navegar; 18 trayectorias de giros y pulsaciones (paso a paso y en ráfaga, incluidos los interruptores de CONF) dan la misma imagen que un dibujo desde cero. Un cambio de pestaña envía unos 70 KB; el modelo de simulación estima \~63 ms por cambio y \~128 ms en el peor caso de ráfaga (estimación sin calibrar con la placa).

\- Pendiente: compilar, probar el diseño actual en la placa y medir PR-03 con giros rápidos sostenidos.

\---

&#x20;

\## 4. Decisiones y pendientes

&#x20;

\- IMU: el módulo comprado es un GY-91, pero \*\*no trae magnetómetro\*\*. Trae un BMP280 (presión/altitud) que \*\*no se usará\*\*: el proyecto solo implementa lo que dice el informe (acelerómetro y giroscopio para RF-06).

\- Sensores del informe: MAX30102 (pulso y SpO2), MLX90614 (temperatura IR), GSR, IMU, INA219 (voltaje, corriente y potencia) y RTC. Pendiente documentar su conexión (GPIO, I2C, ADC).

\- Módulo Bluetooth BLE, buzzer y motor de vibración: pendiente documentar su conexión; ya tienen interruptor en CONF.

\- Alimentación (batería 18650, TP4056 y elevador): pendiente de documentar.

\---

&#x20;

\## Historial

&#x20;

| Fecha | Cambio |

|---|---|

| 2026-10-31 | Se crea el documento con las conexiones y parámetros de la pantalla. |

| 2026-10-31 | Se agregan las conexiones del encoder KY-040 (GPIO 10, 11 y 12, alimentado a 3,3 V). |

| 2026-10-31 | El driver de la pantalla pasa a la carpeta `ili9488/` como librería. Se actualiza la línea base de relleno completo a 668 ms. El encoder se simplifica (solo flancos de bajada de CLK y SW). |

| 2026-10-31 | El encoder queda validado tras corregir el cableado. |

| 2026-10-31 | Se agrega la regla de descarte de rebotes de CLK (5 ms tras una subida); el encoder queda validado con giros en ambos sentidos sin eventos falsos. Se documenta la dependencia de la velocidad de la pantalla respecto al loop (808 ms con diagnóstico). |

| 2026-10-31 | Se agrega el menú (`menu.c/.h`, 4 pestañas) y `lcd\_draw\_idle()`. El antirrebote del pulsador pasa a contar desde el último flanco (SW con interrupción en ambos flancos). |

| 2026-10-31 | El menú separa estado lógico y dibujo (agrupa giros rápidos). PR-03 medido en la placa: máximo 405 ms antes, 162 ms después; requisito cumplido. |

| 2026-10-31 | Rediseño de la interfaz: figura central (`figura.c/.h`, `lcd\_image\_push`), 5 pestañas con subsecciones, 4 cajas por sensor, franja inferior, pestaña CONF con interruptores de BLE, buzzer y vibración. Envío de píxeles de hasta 3 bytes por pasada. Pendiente de probar en la placa. |

| 2026-10-31 | Decisión: el GY-91 no tiene magnetómetro; se usa solo acelerómetro y giroscopio y no se usa el BMP280. |

&#x20;

