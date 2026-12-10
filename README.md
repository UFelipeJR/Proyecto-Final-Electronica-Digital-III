# Pipboy

**Proyecto:** Segunda iteración y actualización del proyecto — Electrónica Digital III  
**Integrantes:** Felipe Jiménez Ramírez, Jose Manuel Arias Toro, Sergio Andrés Alarcón López y Leonel José Pimienta Rodríguez

## Nombre del proyecto

Pipboy

## Descripción

El proyecto consiste en el desarrollo de un brazalete inteligente inspirado en el Pip-Boy de Fallout y en algunas de las funciones que encontramos en los smartwatches convencionales. Como equipo nos planteamos construir un dispositivo que permita monitorear diferentes variables relacionadas con el estado de salud del usuario y consultarlas en una pantalla TFT. Para interactuar con el dispositivo decidimos utilizar un codificador rotativo con pulsador, con el que podemos navegar por los menús y seleccionar las opciones disponibles.

Entre las funcionalidades del proyecto se encuentran la estimación del ritmo cardíaco y la saturación de oxígeno en la sangre (SpO₂), la medición de la temperatura superficial y la respuesta galvánica de la piel. A partir de las señales fisiológicas buscamos determinar si el usuario se encuentra bajo estrés. También incorporamos la lectura de aceleración y velocidad angular, el conteo de pasos, la medición de voltaje, corriente y potencia, la estimación del porcentaje de batería y la consulta de la fecha y hora.

Adicionalmente, el dispositivo cuenta con comunicación inalámbrica Bluetooth BLE para consultar las mediciones desde otro dispositivo compatible, un buzzer y un motor de vibración para las notificaciones. A medida que avanzamos en el desarrollo del firmware también incorporamos opciones para configurar el brillo, la transmisión de datos y las notificaciones, así como una vista para consultar el estado de los sensores y actuadores.

Nuestro propósito es que el dispositivo sirva como una herramienta de monitoreo orientativo. Las mediciones y estimaciones no deben interpretarse como un diagnóstico médico ni como un sustituto de una valoración profesional.

## Viabilidad económica

### Presupuesto de la segunda iteración

Este es el presupuesto que realizamos cuando planteamos la segunda iteración del proyecto. Lo conservamos como referencia, ya que durante el desarrollo cambiamos varios componentes y todavía nos falta actualizar los costos con los precios de compra del montaje final. Los valores están expresados en pesos colombianos (COP).

### Presupuesto de Componentes Electrónicos

| **Componente** | **Descripción** | **Costo ($)** |
| --- | --- | --- |
| Raspberry Pi Pico RP2040 | Microcontrolador encargado de procesar los datos y controlar el sistema. | 25.000 |
| Pantalla TFT con driver ILI9488 | Interfaz gráfica a color para visualización de datos. | 82.600 |
| Encoder Rotativo KY040 | Control de navegación y selección en menús. | 4.600 |
| Sensor Ritmo cardiaco y oxígeno en sangre | Medición de pulso y saturación de oxígeno (SpO2). | 24.000 |
| Sensor de Temperaturas MLX90614 | Medición de temperatura corporal sin contacto por infrarrojos. | 50.000 |
| INA-219 | Monitoreo de voltaje, corriente y potencia del sistema. | 17.900 |
| GY-521 | Acelerómetro y giroscopio de 6 ejes (módulo MPU6050). | 18.000 |
| Sensor GSR | Medición de respuesta galvánica de la piel (sudoración/estrés). | 71.400 |
| Sensor DS1307 | Reloj de tiempo real (RTC) para el registro temporal de eventos. | 5.700 |
| Módulo Bluetooth HM-10 4.0 | Comunicación inalámbrica de bajo consumo (BLE). | 30.000 |
| Buzzer Activo | Generación de alertas sonoras del sistema. | 1.200 |
| Motor vibrador | Generación de notificaciones hápticas y alarmas silenciosas. | 6.000 |
| Módulo TP4056 con protección | Gestión de carga y protección de una batería de litio 18650. | 7.000 |
| **Subtotal** |  | **343.400** |

### Componentes Adicionales de Alimentación y Conexión

| **Componente** | **Descripción** | **Costo ($)** |
| --- | --- | --- |
| Batería recargable 18650 | Fuente de alimentación portátil del dispositivo. | 18.000 |
| Portabatería 18650 | Soporte para la conexión de la batería al circuito. | 3.000 |
| Convertidor elevador de voltaje | Generación de una tensión de alimentación superior a la de la batería cuando sea necesario. | 4.000 |
| Conversor de niveles lógicos | Adaptación de señales entre componentes que operan con diferentes niveles de tensión. | 6.000 |
| Batería de respaldo RTC | Conservación de la fecha y hora cuando se interrumpe la alimentación principal. | 4.000 |
| Interruptor de encendido | Permite conectar y desconectar la alimentación del sistema. | 2.000 |
| Componentes electrónicos auxiliares | Resistencias, transistores, diodos y capacitores necesarios para el acondicionamiento y control. | 5.000 |
| **Subtotal** |  | **42.000** |

### Materiales y Servicios

| **Material o servicio** | **Descripción** | **Costo ($)** |
| --- | --- | --- |
| Placa perforada | Base para el montaje y soldadura de los componentes electrónicos. | 8.000 |
| Cables Dupont | Conexiones eléctricas durante las etapas de desarrollo y pruebas. | 7.000 |
| Cable para conexiones | Cableado para las conexiones permanentes del prototipo. | 5.000 |
| Cable USB | Programación y alimentación de la Raspberry Pi Pico. | 5.000 |
| Correas y velcro | Sistema de sujeción del brazalete al brazo del usuario. | 8.000 |
| Material aislante | Cinta aislante y termorretráctil para proteger las conexiones eléctricas. | 5.000 |
| Estaño y consumibles | Materiales necesarios para el proceso de soldadura y ensamblaje. | 5.000 |
| Filamento para impresión 3D | Material disponible para fabricar la carcasa y sus soportes. | 0 |
| Servicio de impresión 3D | Fabricación de la carcasa mediante impresora propia de uno de los participantes. | 0 |
| Diseño y programación | Desarrollo del software y diseño del prototipo realizados por los participantes. | 0 |
| Transporte y envíos | Gastos estimados asociados a la adquisición de componentes y materiales. | 15.000 |
| **Subtotal** |  | **58.000** |

### Presupuesto General

| **Categoría** | **Costo ($)** |
| --- | --- |
| Componentes electrónicos principales | 343.400 |
| Componentes adicionales de alimentación y conexión | 42.000 |
| Materiales y servicios | 58.000 |
| Subtotal del proyecto | 443.400 |
| Reserva para imprevistos (10%) | 44.340 |
| **Costo total estimado** | **487.740** |

### Análisis de viabilidad económica

El proyecto cuenta con cuatro integrantes y, de acuerdo con el presupuesto inicial, estimamos un costo total de $487.740 COP, incluyendo una reserva del 10 % para imprevistos. Si dividimos este valor de manera equitativa, cada integrante tendría que aportar $121.935 COP. Consideramos que este presupuesto era viable para nosotros y buscamos reducir los gastos comparando precios entre proveedores y aprovechando los componentes y materiales que ya teníamos disponibles. Además, uno de los integrantes cuenta con una impresora 3D, lo que nos permite fabricar la carcasa sin contratar un servicio de impresión externo.

Debido a los cambios que realizamos durante el desarrollo, todavía debemos actualizar el presupuesto con los precios de los nuevos componentes, el ADC, las celdas NiMH y los demás materiales que utilizamos. Por esta razón, el valor anterior corresponde al estimado inicial y no al costo final del Pipboy.

## Interpretación y delimitación

Con el Pipboy buscamos que el usuario pueda consultar diferentes parámetros fisiológicos y conocer el estado del dispositivo sin tener que conectarlo permanentemente a un computador o celular. El brazalete está pensado para utilizarse en condiciones normales, principalmente en interiores. Debido a la forma en que está construido, no contemplamos que sea resistente al agua o al polvo ni que pueda utilizarse en condiciones climáticas extremas.

### Alcance

El proyecto abarca el diseño de la circuitería y el modelado 3D de la carcasa, la construcción del prototipo y el desarrollo del firmware. Buscamos adquirir y procesar las señales de los sensores, presentar las mediciones localmente y transmitir los datos de forma inalámbrica. No hace parte del alcance desarrollar una aplicación móvil propia, incorporar geolocalización ni certificar el dispositivo para uso médico.

### Actores

- **Portador:** persona que lleva el Pipboy en su brazo, interactúa con el dispositivo y de quien se obtienen las mediciones fisiológicas.
- **Observador:** el mismo portador u otra persona autorizada que consulta los datos desde un dispositivo externo compatible.

### Entradas

- **Físicas:** giros en ambos sentidos y pulsaciones del codificador rotativo KY-040.
- **Fisiológicas:** señales ópticas obtenidas con el MAX30102, radiación infrarroja captada por el MLX90614 y respuesta galvánica de la piel obtenida con el circuito GSR.
- **Inerciales:** aceleración y velocidad angular en los tres ejes del dispositivo, obtenidas con el BMI160.
- **Eléctricas:** energía suministrada por las tres celdas NiMH y mediciones de voltaje y corriente del sistema.
- **Otras entradas:** ajustes de fecha, hora y configuración, estado de la comunicación inalámbrica y disponibilidad de los sensores.

### Salidas

- **Visuales:** menús, mediciones, estimaciones, estados y advertencias presentados en la pantalla TFT.
- **Inalámbricas:** paquetes de telemetría transmitidos por Bluetooth BLE mediante el HC-08.
- **Sonoras:** tonos de notificación y alerta generados por el buzzer pasivo.
- **Hápticas:** patrones de vibración generados por el motor.

### Modos de operación

- **Modo de operación normal (monitoreo):** se adquieren y procesan las señales de los sensores, se actualiza la interfaz y se transmiten los datos cuando la comunicación está habilitada y existe una conexión.
- **Modo de espera por inactividad:** cuando el usuario deja de interactuar con el dispositivo durante un tiempo, se suspende la visualización. Al volver a interactuar con él se reactiva la pantalla, siempre que haya energía suficiente. Esto no significa que se suspendan todas las mediciones.
- **Condición de alerta:** cuando ocurre alguno de los eventos definidos, se generan las notificaciones correspondientes. Las alertas pueden ocurrir mientras el dispositivo sigue funcionando normalmente.
- **Modo de batería agotada:** se reduce la actividad del sistema y se conserva la supervisión de la alimentación para poder recuperar el funcionamiento cuando se restablezcan las condiciones necesarias.

### Supuestos

- El usuario utilizará el brazalete en un ambiente interior o bajo condiciones ambientales estables y secas.
- Para recibir los datos por Bluetooth suponemos que se dispone de un celular compatible con una aplicación genérica BLE. El monitoreo local no requiere que el celular esté conectado.
- Para las mediciones de pulso y GSR es necesario mantener un contacto adecuado con los sensores. En el caso de la temperatura superficial se debe mantener una distancia adecuada, ya que la medición se realiza sin contacto.
- Sabemos que los movimientos del usuario y la calibración del montaje pueden afectar las mediciones, por lo que debemos tenerlos en cuenta al evaluar los resultados.

## Especificaciones de requisitos

A partir de la propuesta inicial y de los cambios que hemos realizado durante el desarrollo, organizamos los requisitos según las funciones que queremos que cumpla el sistema y las características que esperamos de él. Las soluciones que escogimos, como los sensores, los protocolos y los algoritmos, las describimos aparte en las decisiones de diseño.

Conservamos los requisitos que todavía no hemos cumplido y añadimos las funciones que fueron surgiendo durante el proyecto. En las tablas, **Implementado** significa que la función está contemplada en el firmware, pero aún debe comprobarse en el prototipo. Para los RNF usamos **Sí** cuando la característica se identifica en el diseño o el equipo reporta su cumplimiento, **Parcial** cuando existe una implementación pero falta comprobar el desempeño o completar algún aspecto, **No** cuando no identificamos la implementación requerida y **Pendiente** cuando todavía falta definir el criterio o realizar la prueba. Los estados corresponden al análisis de cumplimiento del equipo; no sustituyen las evidencias de las pruebas físicas. Indicamos en la tabla cuándo falta registrar o anexar esas evidencias.

Los valores acompañados de **(P)** son criterios que proponemos para las pruebas y que aún debemos acordar como equipo. No corresponden a resultados obtenidos ni a exigencias del profesor.

### Requisitos Funcionales

| ID | Descripción | Fuente | Criterio de verificabilidad | Estado |
| --- | --- | --- | --- | --- |
| RF-01 | El sistema deberá estimar periódicamente la frecuencia cardíaca y la saturación periférica de oxígeno del usuario durante el monitoreo, cuando las señales adquiridas sean válidas. | Propuesta original. | Obtener ambas estimaciones con contacto adecuado y compararlas con un instrumento de referencia. | Parcial: SpO₂ sin calibración del montaje. |
| RF-02 | El sistema deberá permitir al usuario navegar por las opciones de la interfaz gráfica, seleccionarlas y regresar a la vista correspondiente. | Propuesta original e iteración 2. | Recorrer todas las opciones y comprobar las transiciones. | Implementado. |
| RF-03 | El sistema deberá transmitir inalámbricamente las mediciones fisiológicas y los demás datos de telemetría definidos a un dispositivo externo compatible. | Retroalimentación del profesor, iteración 1; ampliación de telemetría. | Recibir e interpretar tramas y contrastarlas con los datos transmitidos. | Implementado. |
| RF-04 | El sistema deberá adquirir la respuesta galvánica de la piel y estimar su conductancia eléctrica. | Propuesta original. | Comprobar la respuesta del sistema ante resistencias conocidas y ante colocación y retiro de los electrodos. | Parcial: conversión pendiente de calibración. |
| RF-05 | El sistema deberá medir el voltaje de la fuente de alimentación y la corriente consumida, y calcular la potencia eléctrica correspondiente. | Propuesta original; ampliación de monitoreo eléctrico. | Contrastar voltaje y corriente con instrumentos de referencia y verificar el cálculo de potencia. | Implementado. |
| RF-06 | El sistema deberá obtener la aceleración y la velocidad angular del dispositivo en sus tres ejes. | Propuesta original. | Comprobar la respuesta a cambios de orientación y rotación en cada eje. | Implementado. |
| RF-07 | El sistema deberá mantener actualizadas de manera autónoma la fecha y la hora, incluso cuando se interrumpa la alimentación principal. | Propuesta original y prueba original de respaldo temporal. | Comprobar la conservación de fecha y hora tras desconectar y restablecer la alimentación principal. | Implementado; respaldo físico pendiente de prueba. |
| RF-08 | El sistema deberá medir la temperatura superficial del usuario sin contacto directo. | Cambios de la segunda iteración. | Medir superficies a diferentes temperaturas y contrastarlas con una referencia superficial. | Implementado. |
| RF-09 | El sistema deberá presentar localmente las mediciones, estimaciones y estados definidos para el monitoreo. | Propuesta original y ampliación del alcance. | Comprobar que las variables y sus estados de disponibilidad se presentan en las vistas correspondientes. | Parcial: la vista inicial no distingue todos los estados del clasificador. |
| RF-10 | El sistema deberá generar notificaciones sonoras ante los eventos y alertas definidos para su operación. | Propuesta original. | Provocar los eventos con notificaciones sonoras habilitadas y comprobar su emisión. | Implementado. |
| RF-11 | El sistema deberá generar notificaciones hápticas ante los eventos y alertas definidos para su operación. | Cambios de la segunda iteración. | Provocar los eventos con notificaciones hápticas habilitadas y comprobar su emisión. | Implementado. |
| RF-12 | El sistema deberá permitir establecer y restablecer la comunicación inalámbrica con un dispositivo compatible y reanudar la transmisión de datos después de una desconexión. | Retroalimentación del profesor, iteración 1. | Conectar, desconectar y reconectar el receptor sin reiniciar manualmente el dispositivo. | Implementado. |
| RF-13 | El sistema deberá permitir consultar y modificar la fecha y hora mediante la interfaz gráfica. | Propuesta original (consulta); ampliación (ajuste). | Consultar, modificar y volver a consultar la fecha y hora. | Implementado. |
| RF-14 | El sistema deberá detectar la indisponibilidad de mediciones y los fallos de comunicación con los sensores, e indicarlos al usuario. | Propuesta original; manejo de fallos. | Desconectar cada sensor antes del arranque y durante la operación, y comprobar que no se presenten datos obsoletos como válidos. | Parcial: detección al arranque y datos antiguos por verificar/corregir. |
| RF-15 | El sistema deberá advertir al usuario durante el encendido que las mediciones no constituyen un diagnóstico médico ni sustituyen la evaluación de un profesional de la salud. | Anterior RNE-01; delimitación del uso. | Comprobar la aparición de una advertencia visible antes o durante el acceso a las mediciones. | Pendiente: no hemos encontrado la advertencia de arranque. |
| RF-16 | El sistema deberá estimar el estado de estrés del usuario a partir de señales fisiológicas válidas e indicar cuando no disponga de información suficiente para clasificar. | Descripción original; definición del requisito de estrés. | Obtener las clases estrés y no estrés con entradas de referencia y distinguir el estado sin clasificación. | Parcial: clasificación integrada; calibración, validación y distinción visual pendientes. |
| RF-17 | El sistema deberá detectar y contabilizar los pasos realizados por el usuario. | Función añadida durante el desarrollo. | Comparar el conteo con una caminata de pasos contabilizados manualmente. | Implementado. |
| RF-18 | El sistema deberá estimar el porcentaje de carga restante de la fuente de alimentación. | Función añadida durante el desarrollo. | Comprobar la evolución de la estimación durante una descarga y contrastarla con una referencia de carga. | Implementado; exactitud pendiente. |
| RF-19 | El sistema deberá detectar movimientos que comprometan las mediciones fisiológicas e invalidar las estimaciones afectadas. | Función añadida durante el desarrollo; calidad de datos. | Introducir movimiento durante la adquisición y verificar la indicación de invalidez y recuperación. | Implementado. |
| RF-20 | El sistema deberá permitir habilitar y deshabilitar la transmisión inalámbrica y las notificaciones sonoras y hápticas de forma independiente. | Función añadida durante el desarrollo. | Cambiar cada ajuste y verificar su efecto sin atribuir al ajuste BLE un apagado físico de la radio. | Implementado. |
| RF-21 | El sistema deberá permitir modificar el brillo de la interfaz visual. | Función añadida durante el desarrollo. | Seleccionar los niveles disponibles y comprobar el cambio de brillo. | Implementado. |
| RF-22 | El sistema deberá permitir consultar el estado operativo de los sensores y actuadores contemplados en el panel de validación. | Función añadida durante el desarrollo; diagnóstico. | Comparar los estados mostrados con estados conocidos de los elementos evaluados. | Implementado. |
| RF-23 | El sistema deberá suspender la visualización tras un periodo de inactividad y reactivarla ante una interacción del usuario cuando la alimentación lo permita. | Modo de espera original; definición del requisito. | Comprobar la suspensión y la reactivación en condiciones normales de alimentación. | Implementado. |
| RF-24 | El sistema deberá detectar la condición de batería agotada, reducir su actividad y recuperar la operación cuando se restablezcan las condiciones de alimentación definidas. | Función añadida durante el desarrollo; gestión energética. | Simular descarga y recuperación con una fuente regulable y comprobar las transiciones. | Implementado. |
| RF-25 | El sistema deberá recuperar automáticamente la operación ante un bloqueo del procesamiento principal. | Función añadida durante el desarrollo; confiabilidad. | Provocar un bloqueo controlado y comprobar el reinicio y recuperación. | Implementado. |

### Requisitos No Funcionales

| ID | Descripción | Fuente | Criterio de verificabilidad | Estado |
| --- | --- | --- | --- | --- |
| RNF-01 | El sistema deberá reflejar las interacciones de navegación en la interfaz gráfica en un tiempo no superior a 200 ms durante la operación normal. | Criterio de usabilidad original. | Medir el tiempo entre la interacción y el cambio visible en pantalla; ninguna medición deberá superar los 200 ms. | Parcial: actualización implementada; falta medir el tiempo de respuesta. |
| RNF-02 | El sistema deberá presentar patrones sonoros y hápticos diferenciables entre los eventos y alertas definidos para su operación, mediante diferencias de duración, número de pulsos o modalidad. | Criterio original de interacción; ajustado a las notificaciones por eventos acordadas durante el desarrollo. | Comparar los patrones definidos para los eventos y comprobar que se distinguen por duración, pulsos o modalidad; verificar su emisión con los canales habilitados. | Sí: patrones distintos definidos en el firmware; falta registrar la comprobación con los actuadores. |
| RNF-03 | El sistema deberá permanecer sujeto al brazo durante los movimientos habituales del usuario, sin desprenderse ni requerir reajustes. | Propuesta inicial; el formato físico se traslada a R-01. | Colocar el brazalete y realizar una caminata, flexiones, extensiones y rotaciones del brazo sin desprendimiento ni reajuste. | Sí (reportado por el equipo): sujeción durante el uso; falta anexar evidencia de PR-16. |
| RNF-04 | El sistema deberá mantener la comunicación inalámbrica sin desconexiones inesperadas dentro del alcance de funcionamiento definido para el proyecto. | Estabilidad de comunicación original. | Probar la transmisión a diferentes distancias y registrar desconexiones; el alcance y las condiciones de prueba se deben acordar antes del ensayo de aceptación. | Parcial: comunicación integrada; falta definir y comprobar el alcance. |
| RNF-05 | El sistema deberá actualizar las mediciones disponibles en la interfaz dentro de los intervalos definidos para cada variable, con una desviación inferior al 10 %. | Periodicidad y tolerancia de la propuesta original. | Registrar los intervalos de actualización y compararlos con los definidos para cada variable; distinguir adquisición, refresco visual y generación de estimaciones. | Parcial: actualización periódica implementada; falta medir la desviación. |
| RNF-06 | El sistema deberá proporcionar una autonomía de al menos 4 horas con su fuente de alimentación portátil. | Autonomía original; mínimo indicado por el equipo en el análisis de cumplimiento. | Medir el tiempo desde carga completa hasta batería agotada bajo condiciones de uso acordadas y comprobar que sea de al menos 4 horas. | Sí (reportado por el equipo): autonomía de al menos 4 horas; falta registrar las condiciones de PR-18. |
| RNF-07 | El sistema deberá proporcionar mediciones repetibles bajo condiciones constantes, dentro de las tolerancias de repetibilidad definidas para cada variable. | Instrumentación electrónica, requisito original. | Registrar varias lecturas por punto estable y comparar su dispersión con los límites acordados para cada variable. | Pendiente: falta definir las tolerancias y comprobar la repetibilidad. |
| RNF-08 | El sistema deberá organizar las mediciones y opciones de navegación del menú en zonas diferenciadas, identificando los datos mediante su nombre, valor y unidad cuando corresponda, y resaltando la opción seleccionada. | Usabilidad original; se concreta la organización de la información y la identificación de la selección. | Revisar la distribución de campos y el resaltado en el firmware. Recorrer las vistas del menú en la pantalla y comprobar que los datos sean legibles, sin recortes ni superposiciones que dificulten la lectura. | Sí: campos y selección diferenciados en el menú; falta anexar la inspección física. |
| RNF-09 | El sistema deberá mantener su funcionamiento con los sensores, la interfaz y la comunicación inalámbrica activos simultáneamente, sin bloqueos ni reinicios inesperados durante el periodo de prueba definido. | Confiabilidad original. | Operar las funciones simultáneamente y registrar bloqueos, reinicios e interrupciones durante el periodo acordado. | Sí (reportado por el equipo): operación simultánea sin bloqueos; falta documentar la duración de PR-20. |
| RNF-10 | El sistema deberá impedir la lectura de las mediciones transmitidas a través de la conexión inalámbrica por dispositivos externos no autorizados. | Seguridad de datos, requisito original; sin norma específica identificada. | Comprobar que un receptor autorizado puede leer los datos y que un segundo receptor no autorizado no puede obtenerlos. | No: no se ha identificado un mecanismo de control de acceso en el firmware revisado; falta comprobar la configuración del módulo BLE. |
| RNF-11 | El sistema deberá impedir el contacto accidental del usuario con conexiones eléctricas y conductores internos durante el uso normal, exceptuando los electrodos previstos para la medición. | Seguridad física original; sin norma específica identificada. | Inspección del ensamblaje y prueba de uso normal sin conductores internos accesibles. | Sí (reportado por el equipo): aislamiento de conexiones; falta anexar la inspección de PR-21. |
| RNF-12 | El sistema deberá estimar el voltaje de alimentación con un error relativo inferior al 5 % respecto a un instrumento de referencia. | Criterio de aceptación original PR-08. | Comparar mediciones en varios puntos del rango de alimentación del prototipo. | Parcial: medición implementada; falta compararla con un instrumento de referencia. |
| RNF-13 | El sistema deberá conservar la fecha y hora con una desviación inferior a un minuto después de interrumpir y restablecer la alimentación principal. | Criterio de aceptación original PR-10. | Comparar fecha y hora con una referencia antes y después de una interrupción controlada de la alimentación principal. | Sí (reportado por el equipo): conservación de fecha y hora; falta anexar la medición de desviación de PR-10. |

En el análisis de cumplimiento registramos 7 requisitos con Sí, 4 con cumplimiento parcial, 1 con No y 1 pendiente, para un total de 13 RNF.

Para no convertir cada parámetro del firmware en un requisito, conservamos las características de funcionamiento de la propuesta inicial y los dos límites de precisión que ya estaban en las pruebas originales (RNF-12 y RNF-13). La periodicidad de clasificación de estrés y de telemetría, la temporización del watchdog, la estrategia de bajo consumo y el número de comprobaciones fallidas de los sensores quedan en las decisiones de diseño. Renumeramos los requisitos no funcionales de forma consecutiva y actualizamos sus referencias en todo el documento.

En el RNF-02 cambiamos el enfoque de los tres estados generales a los eventos que generan notificaciones, ya que lo que buscamos es que el usuario pueda distinguir los avisos. En el RNF-08 concretamos la organización del menú y mantenemos la revisión de legibilidad en la prueba PR-12. En ambos casos podemos reconocer lo que ya está en el firmware sin dar por realizadas las pruebas físicas.

Todavía debemos acordar el alcance de la comunicación (RNF-04), los intervalos por variable (RNF-05), las tolerancias de repetibilidad (RNF-07) y la duración del ensayo de funcionamiento continuo (RNF-09). Para la autonomía (RNF-06) tomamos el mínimo de 4 horas indicado en nuestro análisis de cumplimiento. Falta registrar las condiciones de la prueba y reunir las evidencias correspondientes. No fijamos otros valores sin justificación.

### Requisitos Ambientales

| ID | Descripción | Fuente | Criterio de verificabilidad | Estado |
| --- | --- | --- | --- | --- |
| RA-01 | El sistema deberá operar en ambientes interiores secos a temperaturas ambientales de 15 °C a 35 °C (P), dentro de los límites de todos los componentes. | Condiciones de uso originales; intervalo propuesto. | Verificar límites de componentes y probar el sistema en los extremos y en un punto intermedio. | Pendiente de prueba. |
| RA-02 | El sistema deberá mantener la continuidad de su funcionamiento durante 5 minutos de caminata, flexión, extensión y rotación habituales del brazo (P), sin desconexiones eléctricas ni reinicios. | Entorno mecánico original. | Ejecutar movimientos y registrar interrupciones o reinicios. | Pendiente de prueba física. |
| RA-03 | El sistema deberá mantener sus componentes y conexiones sujetos durante movimientos habituales del brazo y 50 activaciones del motor háptico (P). | Vibraciones previstas en el diseño original. | Inspeccionar el montaje antes y después de las activaciones y comprobar continuidad. | Pendiente de prueba física. |
| RA-04 | El sistema deberá permitir la lectura de valores e indicadores en condiciones de iluminación interior de 100 a 500 lux (P). | Iluminación ambiental original; intervalo propuesto. | Verificar la legibilidad con iluminación medida en ambos extremos y un punto intermedio. | Pendiente de prueba física. |

### Requisitos normativos

Por el momento no hemos identificado una norma específica de cumplimiento obligatorio para este prototipo. En la propuesta inicial incluimos la advertencia de que las mediciones no constituyen un diagnóstico médico como requisito normativo (RNE-01). Decidimos trasladarla a RF-15 porque lo que queremos es que el dispositivo realice la acción de informar al usuario al encenderse. Conservamos también los requisitos de seguridad de la comunicación y del montaje (RNF-10 y RNF-11), sin atribuirlos a una norma que todavía no hemos identificado.

### Parámetros de aceptación pendientes

Todavía nos falta determinar cuánto error y cuánta variación podemos aceptar en algunas de las mediciones. Para ello queremos comparar los resultados con instrumentos de referencia y realizar varias mediciones bajo las mismas condiciones. En la siguiente tabla dejamos las métricas que utilizaremos como punto de partida. En particular, los resultados obtenidos al entrenar el modelo con WESAD no nos permiten asegurar que el prototipo tenga el mismo desempeño al utilizar sus propios sensores.

| Variable | Métrica por definir | Referencia prevista |
| --- | --- | --- |
| Frecuencia cardíaca | Error absoluto en latidos/min y desviación estándar en condiciones estables. | Monitor de frecuencia cardíaca de referencia. |
| SpO₂ | Error en puntos porcentuales y repetibilidad. | Oxímetro de referencia; validación orientativa, no clínica. |
| Temperatura superficial | Error absoluto y repetibilidad en °C. | Superficie de temperatura conocida y termómetro de referencia. |
| Conductancia | Error en µS o error relativo y repetibilidad. | Resistencias conocidas. |
| Corriente y potencia | Error absoluto/relativo y repetibilidad. | Multímetro e instrumentos de referencia. |
| Aceleración y velocidad angular | Error por eje y dispersión en condiciones de referencia. | Orientaciones estáticas y movimiento controlado. |
| Pasos | Error relativo del conteo. | Conteo manual. |
| Carga restante | Error en puntos porcentuales bajo perfil de descarga definido. | Capacidad de referencia y medición de carga. |
| Estrés | F1-score macro, sensibilidad y especificidad. | Señales adquiridas con el prototipo y etiquetas de referencia independientes. |

## Restricciones

| ID | Restricción | Origen | Verificación |
| --- | --- | --- | --- |
| R-01 | El prototipo se desarrollará en formato de brazalete portable en el brazo. | Formato de brazalete de la propuesta inicial. | Inspección del montaje y PR-16. |
| R-02 | El uso del prototipo se limita al monitoreo orientativo; se excluyen diagnóstico médico y certificación clínica. | Delimitación original. | Revisión documental y PR-26. |
| R-03 | No se contempla protección contra ingreso de agua o polvo ni uso en condiciones climáticas extremas. | Alcance original. | Revisión del alcance; no afirmar clasificación IP. |
| R-04 | No se desarrollará una aplicación móvil dedicada ni una función de geolocalización. | Supuestos e iteración 2. | Revisión del alcance. |
| R-05 | La solución no dependerá de un computador o teléfono conectado permanentemente para el monitoreo local. | Concepto de dispositivo portable. | Demostración de operación local sin conexión. |
| R-06 | Los componentes deberán operar dentro de sus límites de alimentación, corriente, temperatura y niveles lógicos. | Hojas de datos de los componentes seleccionados. | Revisión eléctrica, hojas de datos y mediciones. |

Nos falta contrastar con la guía del proyecto final si el uso del RP2040, el lenguaje de programación, las interrupciones, el DMA o los temporizadores son condiciones obligatorias de la práctica. Por ahora los incluimos como decisiones de diseño.

## Decisiones de diseño

### Evolución de la propuesta

Durante esta segunda iteración de la idea hemos realizado algunos cambios, buscando dejar más claro el alcance y el propósito del dispositivo, simplificar la implementación y concentrarnos en las funciones más importantes para este proyecto.

1.  **Selección de la pantalla TFT:** Inicialmente contemplábamos utilizar una pantalla TFT u OLED. Finalmente, decidimos utilizar una pantalla TFT, ya que nos permite desarrollar la interfaz gráfica a color que queremos implementar y se ajustaba al tamaño y presupuesto que teníamos contemplados.

2.  **Selección del codificador rotativo:** En la propuesta inicial considerábamos utilizar una perilla o, si era posible, implementar una pantalla táctil. Decidimos utilizar un codificador rotativo KY-040 porque permite navegar por los menús y seleccionar opciones mediante su pulsador. Además, nos permite simplificar la interacción con el dispositivo.

3.  **Eliminación del módulo GPS:** Inicialmente queríamos incorporar un GPS para obtener información sobre la ubicación del usuario. Sin embargo, decidimos retirar esta funcionalidad para concentrarnos en el monitoreo de variables fisiológicas y reducir la cantidad de componentes que debemos integrar. Con esto también buscamos disminuir el consumo energético, la complejidad y los costos.

4.  **Incorporación del módulo Bluetooth BLE:** Agregamos un módulo Bluetooth para permitir que el dispositivo transmita de forma inalámbrica la información obtenida por los sensores. Consideramos que esta funcionalidad complementa la visualización de los datos en la pantalla, ya que permite consultarlos desde otro dispositivo compatible y responde a la retroalimentación realizada por el docente.

5.  **Incorporación del sensor de temperatura infrarrojo:** Decidimos agregar el sensor MLX90614 para incluir la medición de temperatura superficial sin contacto. Con esto ampliamos las variables fisiológicas que podemos consultar.

6.  **Definición del sistema de vibración háptica:** Desde la idea inicial contemplábamos utilizar un motor de vibración. En esta iteración definimos su función como un sistema de notificaciones hápticas, de manera que pueda complementar los sonidos emitidos por el buzzer permitiendo que el usuario reciba notificaciones mediante vibraciones.

Durante el desarrollo también cambiamos algunos de los componentes que habíamos contemplado al inicio, como la IMU, el monitor de corriente y voltaje, el RTC, el módulo Bluetooth y la fuente de alimentación. En las siguientes tablas dejamos las referencias que aparecen en la configuración actual del firmware. La temática de Fallout se mantiene como parte del concepto de diseño que escogimos para el dispositivo.

### Hardware seleccionado

Estos son los componentes que seleccionamos según la configuración del firmware. Aún debemos contrastar esta lista con los componentes del montaje final.

| ID | Decisión | Trazabilidad | Justificación |
| --- | --- | --- | --- |
| DD-01 | Estética y organización de interfaz inspiradas en el Pip-Boy de Fallout. | RF-02, RF-09, RNF-08 | Concepto estético de la propuesta inicial. PR-15. |
| DD-02 | RP2040 como unidad de procesamiento. | RF-01–RF-25 | Recursos de procesamiento y periféricos. |
| DD-03 | Pantalla TFT ILI9488 mediante SPI. | RF-09, RF-21, RF-23 | Presentación de datos y configuración. |
| DD-04 | Codificador rotativo KY-040 con pulsador. | RF-02 | Navegación y selección sin pantalla táctil. |
| DD-05 | MAX30102 para la adquisición óptica de señales PPG. | RF-01, RF-16 | Adquisición de componentes roja e infrarroja. |
| DD-06 | CJMCU-6701 y ADC MCP3201 para la adquisición GSR. | RF-04, RF-16 | Adquisición y digitalización de la señal electrodérmica. |
| DD-07 | MLX90614 para temperatura superficial. | RF-08 | Medición infrarroja sin contacto. |
| DD-08 | BMI160, en sustitución del MPU6050/GY-521. | RF-06, RF-17, RF-19 | Adquisición inercial y apoyo a la calidad de datos. |
| DD-09 | INA226, en sustitución del INA219. | RF-05, RF-18, RF-24 | Monitoreo eléctrico. |
| DD-10 | DS3231, en sustitución del DS1307. | RF-07, RF-13 | Referencia temporal y conservación con respaldo. |
| DD-11 | HC-08 para BLE, en sustitución del HM-10. | RF-03, RF-12, RF-20, RNF-10 | Telemetría compatible con BLE; seguridad pendiente de confirmar. |
| DD-12 | Buzzer pasivo y motor vibrador controlados mediante PWM; indicadores visuales. | RF-10, RF-11, RF-20 | Notificaciones y retroalimentación. |
| DD-13 | Tres celdas NiMH en serie como alimentación principal, en sustitución de la propuesta de batería 18650. | RF-05, RF-18, RF-24, RNF-06 | Configuración energética del firmware; verificar circuito de alimentación y carga real. |

### Firmware y procesamiento de señales

| ID | Decisión | Requisitos asociados |
| --- | --- | --- |
| DD-14 | Desarrollar en C con Pico SDK y arquitectura orientada a eventos. | RF-01–RF-25, RNF-09 |
| DD-15 | Publicar eventos desde interrupciones y alarmas; atender su procesamiento en el ciclo principal. | RNF-01, RNF-05, RNF-09 |
| DD-16 | Utilizar temporizadores, máquinas de estados y operaciones asíncronas. | RNF-01, RNF-05, RNF-09 |
| DD-17 | Separar los buses I2C y SPI según las necesidades de los dispositivos; emplear DMA en transferencias contempladas por el firmware. | RF-03, RF-04, RF-09, RNF-01 |
| DD-18 | Implementar antirrebote del pulsador mediante temporización y una cola circular para eventos del codificador. | RF-02, RNF-01 |
| DD-19 | Actualizar regiones gráficas modificadas para reducir transferencias de pantalla. | RF-09, RNF-01 |
| DD-20 | Utilizar watchdog de hardware con plazo configurado de 8 s. | RF-25 |
| DD-21 | Adquirir PPG a 100 Hz, filtrar y detectar picos; estimar SpO₂ mediante razón de razones. | RF-01, RF-16 |
| DD-22 | Adquirir GSR a 60 Hz y aplicar media móvil de 12 muestras y diezmado para entregar EDA a 4 Hz al procesamiento fisiológico. | RF-04, RF-16 |
| DD-23 | Utilizar SVM lineal binaria entrenada con WESAD; incorporar la estandarización en los coeficientes exportados. | RF-16 |
| DD-24 | Extraer conteo de picos BVP, rango EDA y media EDA en ventanas de 30 s desplazadas 15 s. | RF-16 |
| DD-25 | Usar información inercial para detectar movimiento que degrade las señales y estimar pasos mediante filtrado y umbrales. | RF-17, RF-19 |
| DD-26 | Estimar carga mediante relación tensión-estado de carga, compensación y filtrado. | RF-18, RF-24 |
| DD-27 | Organizar la interfaz en seis pestañas: VITAL, MOV, PWR, HORA, CONF y SENS. | RF-02, RF-09, RF-13, RF-20–RF-22 |
| DD-28 | Definir temporizaciones de inactividad, umbrales de batería y patrones de notificación en la configuración. | RF-10, RF-11, RF-23, RF-24 |
| DD-29 | Programar la actualización periódica general y la emisión de telemetría con un periodo nominal de 1 s, cuando corresponda. | RF-03, RF-09, RNF-05 |
| DD-30 | Comprobar periódicamente la comunicación con los sensores e indicar la pérdida persistente tras tres comprobaciones consecutivas fallidas de un sensor previamente operativo. | RF-14 |
| DD-31 | Reducir la actividad del dispositivo en el estado de batería agotada, conservando las funciones necesarias para detectar la recuperación de la alimentación. | RF-24, RNF-06 |

## Implementación del firmware

El código que desarrollamos se encuentra en la carpeta [`firmware/`](firmware/). Decidimos dividirlo en módulos para separar el manejo de los periféricos, el procesamiento de las señales, la interfaz gráfica, las notificaciones y la comunicación inalámbrica.

Para coordinar las diferentes tareas utilizamos una arquitectura orientada a eventos. Aprovechamos las interrupciones y las alarmas de los temporizadores para indicar cuándo hay una tarea pendiente, y atendemos esas tareas en el ciclo principal. Con esto buscamos que las rutinas de interrupción realicen poco trabajo y que el microcontrolador pueda atender los distintos periféricos sin permanecer esperando durante periodos prolongados. Aun así, hay esperas cortas necesarias para cumplir la temporización de algunos componentes.

### Clasificación experimental de estrés

Para estimar el estado de estrés decidimos utilizar un modelo de aprendizaje automático. Entrenamos una SVM con kernel lineal utilizando el dataset WESAD y llevamos los coeficientes obtenidos al firmware. El procedimiento que sigue el dispositivo es el siguiente:

1. Adquirimos la señal PPG del MAX30102 y la señal GSR.
2. Filtramos las señales, detectamos los picos de pulso y convertimos la señal GSR a conductancia.
3. Reunimos ventanas de datos de 30 segundos y descartamos aquellas que no cumplen las condiciones de calidad de las señales, por ejemplo, por movimiento excesivo.
4. Obtenemos tres características: el conteo de picos de BVP, el rango de EDA y la media de EDA.
5. Evaluamos la SVM utilizando los coeficientes exportados, en los que ya está incorporada la estandarización de las características.
6. Clasificamos el resultado como estrés o no estrés. Cuando no hay suficientes datos válidos, no se genera una clasificación. Cada 15 segundos se intenta obtener una nueva estimación.

Uno de los aspectos que todavía debemos comprobar es que las características calculadas por el RP2040 correspondan a las que utilizamos para entrenar el modelo, tanto en sus unidades como en el procesamiento de las señales. También debemos evaluar el modelo con mediciones adquiridas directamente por el Pipboy, ya que verificar que la SVM se implementó correctamente no es lo mismo que verificar que clasifica bien las señales del usuario.

### Limitaciones identificadas y requisitos pendientes

| Aspecto | Aspecto por mejorar o comprobar | Requisitos relacionados |
| --- | --- | --- |
| GSR y estrés | Conversión de GSR provisional y diferencias entre procesamiento de entrenamiento y procesamiento causal del dispositivo. | RF-04, RF-16, RNF-07 |
| SpO₂ | Relación de estimación sin calibración específica para el montaje. | RF-01, RNF-07 |
| Clasificación no disponible | La figura de inicio no permite distinguir claramente entre no estrés y falta de datos para clasificar. | RF-09, RF-16 |
| Comunicación y privacidad | No se acredita un mecanismo de control de acceso; la integridad por checksum no sustituye autenticación o confidencialidad. Desactivar telemetría no equivale a apagar el módulo. | RF-20, RNF-10 |
| Fallos de sensores | Debemos comprobar qué ocurre si un sensor está desconectado desde el encendido y evitar mostrar lecturas anteriores como si fueran actuales. | RF-14, DD-30 |
| Patrones de notificación | Definimos patrones según los eventos y alertas, por ejemplo, batería baja, batería crítica y estrés. Falta comprobar físicamente su emisión y diferenciación. | RNF-02 |
| Organización de la interfaz | El menú tiene campos separados para los datos y resalta la selección. Falta revisar la legibilidad de todas las vistas en el prototipo, incluyendo posibles recortes de texto. | RNF-08 |
| Advertencia inicial | No se identificó su implementación en la revisión previa. | RF-15 |
| Autonomía y tiempos | Reportamos una autonomía de al menos 4 horas. Falta documentar las condiciones de esa medición, así como medir el consumo, los tiempos de respuesta y la estabilidad del enlace. | RNF-01, RNF-04–RNF-06, RNF-09, RF-24 |

Aunque algunos de estos aspectos todavía no están resueltos, decidimos mantener los requisitos correspondientes. Así podemos identificar qué nos falta por completar o comprobar en las pruebas del prototipo.

## Planificación de la verificación

Para comprobar los requisitos definimos las siguientes pruebas. Mantuvimos las pruebas de la propuesta original, completamos las que faltaban y añadimos otras para las funciones que incorporamos durante el desarrollo. Antes de realizar las pruebas debemos acordar los criterios marcados con (P) y registrar los resultados que obtengamos.

### Especificación de pruebas

| ID prueba | Requisito(s) o decisión | Objetivo y procedimiento | Criterio de aceptación | Método |
| --- | --- | --- | --- | --- |
| PR-01 | RF-01 | Registrar estimaciones simultáneas del Pipboy y un instrumento de referencia durante reposo con contacto adecuado; repetir con pérdida de contacto. | Las estimaciones responden a la referencia y los datos inválidos se identifican. El error debe compararse con los límites que definamos para cada variable; no basta con obtener valores dentro de rangos fisiológicos normales. | Prueba |
| PR-02 | RF-02 | Recorrer menús y ajustes, girar en ambos sentidos y pulsar para seleccionar y regresar según la interfaz. | Cada acción produce la transición correspondiente. | Demostración |
| PR-03 | RNF-01 | Medir el intervalo desde el evento físico hasta el cambio visible mediante video de alta velocidad o instrumentación de señal y pantalla, en diez interacciones. | Todas las mediciones son ≤ 200 ms. | Prueba |
| PR-04 | RF-03 | Conectar un receptor BLE, capturar tramas y compararlas con la información de origen sincronizada temporalmente. | Los campos recibidos se interpretan y coinciden con los enviados, considerando únicamente formato y resolución. | Prueba |
| PR-05 | RF-12, RNF-04 | Conectar, desconectar y reconectar el receptor; ensayar la transmisión a diferentes distancias, registrando tramas y desconexiones. | Reanudación sin reinicio manual; sin desconexiones inesperadas dentro del alcance acordado. Si este alcance no se ha definido, la aceptación de RNF-04 queda pendiente. | Prueba |
| PR-06 | RNF-10 | Utilizar un receptor autorizado y un segundo receptor no autorizado. Intentar leer telemetría con el segundo, también tras desconectar el primero. Revisar los mecanismos de acceso del módulo. | El autorizado recibe datos y el no autorizado no logra leerlos. | Prueba / análisis |
| PR-07 | RF-04 | Sustituir los electrodos por resistencias conocidas dentro del rango de operación; calcular G = 1/R y comparar en unidades consistentes. Comprobar colocación y retiro de electrodos. | Respuesta de conductancia coherente con la referencia e indicación de pérdida de contacto según el alcance; tolerancia pendiente de aprobación. | Prueba |
| PR-08 | RF-05, RNF-12 | Medir voltaje y corriente con instrumentos de referencia en varios puntos del rango de operación y bajo diferentes cargas. Verificar P = V × I. | Error relativo de voltaje < 5 %; variación coherente de corriente y potencia calculada consistente con las lecturas. Tolerancia de corriente pendiente. | Prueba |
| PR-09 | RF-06 | Cambiar la orientación respecto a la gravedad y rotar controladamente alrededor de cada eje. | Respuesta por eje correspondiente al movimiento; en reposo el acelerómetro conserva la componente de gravedad y el giroscopio se aproxima a cero. | Prueba |
| PR-10 | RF-07, RF-13, RNF-13 | Ajustar el reloj con una referencia, consultar la fecha y hora, interrumpir la alimentación principal y restablecerla. Registrar la duración de la interrupción. | Conservación de fecha y hora con desviación < 60 s respecto a la referencia. | Prueba |
| PR-11 | RF-08 | Medir superficies con temperaturas de referencia diferentes, controlando distancia y condiciones de medición. | Respuesta coherente con la temperatura superficial de referencia; límite de error del montaje pendiente de aprobación. | Prueba |
| PR-12 | RF-09, RNF-08 | Revisar en el firmware la organización del menú y recorrer las vistas en el prototipo con valores representativos, extremos admitidos y condiciones de indisponibilidad. | Las mediciones y estados se presentan en las vistas correspondientes; el menú identifica los datos con nombre, valor y unidad cuando aplica, y resalta la selección. Comprobar además que no haya recortes ni superposiciones que dificulten la lectura. | Análisis / inspección |
| PR-13 | RF-10, RF-11, RNF-02 | Revisar las secuencias de notificación en el firmware; habilitar los canales sonoro y háptico, activar los eventos definidos y registrar duración, pulsos y canal. | Los patrones definidos se distinguen por duración, número de pulsos o modalidad, y cada evento genera su notificación correspondiente con los canales habilitados. | Análisis / demostración / prueba |
| PR-14 | RF-14, DD-30 | Desconectar cada sensor antes de encender y durante el funcionamiento; registrar disponibilidad, datos retenidos y comprobaciones fallidas. | Indicación de datos no disponibles sin presentarlos como vigentes; comprobar además la lógica de aviso configurada en DD-30. | Prueba |
| PR-15 | DD-01 | Comparar la interfaz con referencias visuales del Pip-Boy de Fallout. | La interfaz conserva los elementos visuales que escogimos como referencia. | Inspección |
| PR-16 | R-01, RNF-03 | Colocar el brazalete y realizar caminata, flexión, extensión y rotación del brazo. | Formato de brazalete y sujeción sin desprendimiento ni reajuste manual. | Prueba |
| PR-17 | RNF-05 | Registrar marcas temporales de las actualizaciones de cada variable disponible; distinguir adquisición, actualización de interfaz y estimaciones por ventana. | Desviación < 10 % respecto al intervalo definido para cada variable. Si falta definir un intervalo, su aceptación queda pendiente. | Prueba |
| PR-18 | RNF-06 | Operar desde carga completa hasta batería agotada con monitoreo activo y registrar el brillo, el uso de BLE y demás condiciones del ensayo. | Autonomía de al menos 4 horas bajo las condiciones de uso registradas. | Prueba |
| PR-19 | RNF-07 | Registrar varias lecturas por punto estable y calcular su desviación estándar; documentar referencia, resolución y condiciones. | Dispersión dentro del límite acordado para cada variable. Si no se han definido los límites, el resultado de aceptación queda pendiente. | Prueba |
| PR-20 | RNF-09 | Operar los sensores, la interfaz y la comunicación simultáneamente durante el periodo de prueba acordado, registrando eventos y reinicios. | Sin bloqueos ni reinicios inesperados; adquisición y comunicación operativas. Si no se ha definido el periodo, la aceptación queda pendiente. | Prueba |
| PR-21 | RNF-11 | Inspeccionar montaje y simular uso normal, verificando accesibilidad de conductores. | Sin conductores internos ni conexiones expuestas al contacto accidental; se exceptúan electrodos de medición previstos. | Inspección / prueba |
| PR-22 | RA-01 | Comprobar límites ambientales de los componentes y realizar ensayos en ambiente seco a 15, 25 y 35 °C (P). | Operación sin fallos en los tres puntos de ensayo dentro de los límites de componentes. | Análisis / prueba |
| PR-23 | RA-02 | Realizar los movimientos de brazo y caminata definidos durante 5 min (P) con monitoreo activo. | Sin reinicios, pérdida de alimentación ni desconexiones eléctricas. | Prueba |
| PR-24 | RA-03 | Realizar movimientos habituales y 50 activaciones hápticas (P); inspeccionar el ensamblaje y continuidad eléctrica antes y después. | Sin aflojamiento, desplazamiento ni pérdida de continuidad. | Inspección / prueba |
| PR-25 | RA-04 | Medir iluminación ambiental a 100, 300 y 500 lux (P) y comprobar la lectura de los indicadores y valores. | Información legible en los tres puntos de prueba con el brillo seleccionado para el ensayo documentado. | Prueba |
| PR-26 | RF-15, R-02 | Encender el prototipo desde apagado e inspeccionar la advertencia. | Advertencia visible de que no constituye diagnóstico ni sustituye evaluación profesional antes o durante el acceso a las mediciones. | Inspección |
| PR-27 | RF-09, RF-16 | Inyectar vectores de características de ambas clases y simular una ventana insuficiente; comparar puntaje y clase con el modelo de referencia y revisar la interfaz. | Clases coincidentes con la referencia y estado sin clasificación distinguible. Definir la tolerancia del puntaje y revisar los casos cercanos al umbral. | Prueba |
| PR-28 | RF-13 | Modificar fecha y hora desde la interfaz y comprobar la lectura posterior y avance temporal. | Los cambios seleccionados se aplican y el reloj continúa actualizándose. | Demostración |
| PR-29 | RF-16, DD-24 | Adquirir ventanas consecutivas válidas e inválidas; comparar las tres características y el puntaje con el procesamiento de referencia. Registrar tiempos y realizar una validación independiente con señales reales etiquetadas. | Equivalencia de clase y ausencia de clasificación con entradas inválidas; comprobar la temporización definida en DD-24 como parte del diseño. Desempeño real pendiente de protocolo y límites acordados. | Prueba / análisis |
| PR-30 | RF-17 | Realizar una caminata de 100 pasos (P) contabilizados manualmente y una prueba en reposo. | Conteo responde a la marcha; registrar error y falsos pasos. Límite cuantitativo pendiente de aprobación. | Prueba |
| PR-31 | RF-18 | Registrar porcentaje estimado durante una descarga controlada y comparar con una referencia de capacidad o carga. | Evolución consistente y registro del error; tolerancia pendiente de aprobación. | Prueba |
| PR-32 | RF-19 | Adquirir datos con contacto adecuado, introducir movimiento excesivo y volver al reposo. | Los datos afectados se invalidan y el monitoreo recupera resultados válidos cuando se restablecen las condiciones. | Prueba |
| PR-33 | RF-20, RF-21 | Habilitar/deshabilitar cada canal y la telemetría, y seleccionar cada nivel de brillo. | Cada ajuste tiene el efecto previsto; la opción de Bluetooth controla el envío de datos, no necesariamente la alimentación del módulo. | Demostración |
| PR-34 | RF-22 | Consultar panel de validación y comparar indicaciones con condiciones conocidas de sensores y actuadores. | Los elementos contemplados presentan su estado correspondiente. | Demostración / prueba |
| PR-35 | RF-23 | Dejar el dispositivo inactivo en operación normal y después interactuar con él. Registrar temporizaciones. | La visualización se suspende y se reactiva ante una interacción cuando la alimentación lo permite. | Prueba |
| PR-36 | RF-24, DD-31 | Simular descarga y recuperación con fuente regulable apropiada, sin conectar simultáneamente baterías no diseñadas para ello; medir consumo en ambos estados a tensión comparable. | Transiciones de actividad correspondientes; registrar el cambio de consumo para comprobar la decisión de diseño. | Prueba |
| PR-37 | RF-25, DD-20 | Inducir un bloqueo controlado del procesamiento principal en una versión de prueba y registrar la última confirmación de funcionamiento y el reinicio. | Recuperación de la operación normal; comprobar el plazo configurado en DD-20 como parte del diseño. | Prueba |
| PR-38 | DD-29 | Registrar marcas temporales de tramas emitidas mientras la comunicación está habilitada y conectada. | Comprobar el periodo nominal configurado y registrar la desviación observada, como verificación del diseño. | Prueba |
| PR-39 | R-05 | Desconectar el receptor y operar las funciones locales con la alimentación propia. | Monitoreo e interfaz operativos sin conexión permanente a equipo externo. | Demostración |
| PR-40 | R-06 | Revisar hojas de datos y esquema; medir alimentación y niveles lógicos en las condiciones previstas. | Tensiones, corrientes y niveles dentro de límites aplicables; condiciones térmicas compatibles. | Análisis / prueba |

### Matriz de trazabilidad requisito-prueba

En esta matriz relacionamos los requisitos con las pruebas que utilizaremos para verificarlos. Conservamos los identificadores de los RF y las pruebas. La estética del Pip-Boy corresponde a DD-01, el formato del brazalete a R-01, su sujeción a RNF-03 y la advertencia de uso no médico del antiguo RNE-01 a RF-15. Las pruebas PR-15 y PR-26 se mantienen para revisar la estética y la advertencia de arranque, respectivamente.

| Requisito / decisión | Tipo | Prueba(s) | Método de verificación |
| --- | --- | --- | --- |
| RF-01 | Funcional | PR-01 | Prueba |
| RF-02 | Funcional | PR-02 | Demostración |
| RF-03 | Funcional | PR-04 | Prueba |
| RF-04 | Funcional | PR-07 | Prueba |
| RF-05 | Funcional | PR-08 | Prueba |
| RF-06 | Funcional | PR-09 | Prueba |
| RF-07 | Funcional | PR-10 | Prueba |
| RF-08 | Funcional | PR-11 | Prueba |
| RF-09 | Funcional | PR-12, PR-27 | Inspección; Prueba |
| RF-10 | Funcional | PR-13 | Demostración / prueba |
| RF-11 | Funcional | PR-13 | Demostración / prueba |
| RF-12 | Funcional | PR-05 | Prueba |
| RF-13 | Funcional | PR-10, PR-28 | Prueba; Demostración |
| RF-14 | Funcional | PR-14 | Prueba |
| RF-15 | Funcional | PR-26 | Inspección |
| RF-16 | Funcional | PR-27, PR-29 | Prueba; Prueba / análisis |
| RF-17 | Funcional | PR-30 | Prueba |
| RF-18 | Funcional | PR-31 | Prueba |
| RF-19 | Funcional | PR-32 | Prueba |
| RF-20 | Funcional | PR-33 | Demostración |
| RF-21 | Funcional | PR-33 | Demostración |
| RF-22 | Funcional | PR-34 | Demostración / prueba |
| RF-23 | Funcional | PR-35 | Prueba |
| RF-24 | Funcional | PR-36 | Prueba |
| RF-25 | Funcional | PR-37 | Prueba |
| RNF-01 | No funcional | PR-03 | Prueba |
| RNF-02 | No funcional | PR-13 | Análisis / demostración / prueba |
| RNF-03 | No funcional | PR-16 | Prueba |
| RNF-04 | No funcional | PR-05 | Prueba |
| RNF-05 | No funcional | PR-17 | Prueba |
| RNF-06 | No funcional | PR-18 | Prueba |
| RNF-07 | No funcional | PR-19 | Prueba |
| RNF-08 | No funcional | PR-12 | Análisis / inspección |
| RNF-09 | No funcional | PR-20 | Prueba |
| RNF-10 | No funcional | PR-06 | Prueba / análisis |
| RNF-11 | No funcional | PR-21 | Inspección / prueba |
| RNF-12 | No funcional | PR-08 | Prueba |
| RNF-13 | No funcional | PR-10 | Prueba |
| RA-01 | Ambiental | PR-22 | Análisis / prueba |
| RA-02 | Ambiental | PR-23 | Prueba |
| RA-03 | Ambiental | PR-24 | Inspección / prueba |
| RA-04 | Ambiental | PR-25 | Prueba |
| R-01 | Restricción | PR-16 | Prueba |
| R-02 | Restricción | PR-26 y revisión documental | Inspección |
| R-03 | Restricción | Revisión de alcance | Análisis |
| R-04 | Restricción | Revisión de alcance | Análisis |
| R-05 | Restricción | PR-39 | Demostración |
| R-06 | Restricción | PR-40 | Análisis / prueba |
| DD-01 | Decisión | PR-15 | Inspección |
| DD-20 | Decisión | PR-37 | Prueba |
| DD-24 | Decisión | PR-29 | Prueba / análisis |
| DD-29 | Decisión | PR-38 | Prueba |
| DD-30 | Decisión | PR-14 | Prueba |
| DD-31 | Decisión | PR-36 | Prueba |

### Registro de resultados

Para cada prueba registraremos la fecha, la versión del firmware, la configuración del dispositivo, los instrumentos utilizados, los datos obtenidos y el resultado (cumple, no cumple, no concluyente o no ejecutada). También guardaremos las evidencias y observaciones. Por ahora no incluimos registros experimentales completos en esta sección. Los estados de cumplimiento indicados en los RNF recogen la evaluación reportada por el equipo y la revisión del firmware, con las evidencias pendientes señaladas en cada caso.

## Preguntas pendientes

- ¿En qué condiciones se obtuvo la autonomía reportada de al menos 4 horas y cómo varía con el brillo de la pantalla, la comunicación BLE y el procesamiento de las señales?
- ¿Cuál fue el costo final del prototipo y qué componentes de alimentación utilizamos en el montaje definitivo?
- ¿Cómo evitamos que el calor generado por la electrónica afecte las mediciones del sensor de temperatura infrarrojo?
- ¿Qué errores y variaciones presentan las mediciones del prototipo y qué límites podemos aceptar para cada una?
- ¿Cómo calibramos el GSR y verificamos que el procesamiento de PPG entregue las mismas características que utilizamos al entrenar el modelo? ¿Qué desempeño tiene con señales adquiridas por el Pipboy?
- ¿Qué mecanismo de seguridad podemos utilizar para evitar el acceso no autorizado a las mediciones transmitidas mediante BLE y cómo comprobamos su funcionamiento?
- ¿Qué restricciones de implementación establece la guía del proyecto final y cuáles de los criterios de prueba que proponemos debemos ajustar?

## Plan de demostración del sistema en la sustentación

El día de la sustentación uno de los integrantes portará el brazalete y utilizará el codificador rotativo, mientras los demás apoyamos con la instrumentación, la consulta de las mediciones desde el celular y la exposición. Planteamos realizar la demostración de la siguiente manera, teniendo en cuenta cuáles requisitos hayamos logrado verificar para ese momento:

1. **Encendido:** encenderemos el dispositivo y presentaremos la pantalla principal. Si la advertencia de uso no médico aún no está implementada, la explicaremos verbalmente e indicaremos que RF-15 sigue pendiente.
2. **Navegación por el menú:** recorreremos las diferentes vistas utilizando el codificador rotativo y mostraremos cómo se seleccionan las opciones. Si contamos con las mediciones de tiempo de respuesta, las presentaremos en este punto.
3. **Signos vitales:** mostraremos las lecturas de ritmo cardíaco, saturación de oxígeno, temperatura superficial y conductancia de la piel de un integrante, aclarando cuáles son estimaciones que aún requieren calibración.
4. **Clasificación de estrés:** explicaremos las características que obtenemos de las señales y cómo funciona el clasificador. Mostraremos el resultado cuando se complete una ventana válida y, si es posible, la condición en la que aún no hay una clasificación disponible. Presentaremos por separado la verificación del algoritmo y su validación con señales reales.
5. **Movimiento e inercia:** moveremos y rotaremos el brazo para mostrar los cambios en las lecturas inerciales y realizaremos una caminata para mostrar el conteo de pasos. Aprovecharemos para comprobar la sujeción del brazalete.
6. **Alimentación del sistema:** mostraremos el voltaje, la corriente, la potencia y el porcentaje estimado de batería. Si las condiciones lo permiten, activaremos y desactivaremos alguna función para observar los cambios en el consumo.
7. **Fecha y hora:** consultaremos y ajustaremos el reloj desde la interfaz, comparándolo con el de un celular.
8. **Comunicación inalámbrica:** conectaremos un celular mediante una aplicación BLE, consultaremos los datos y realizaremos una desconexión y reconexión. La seguridad del enlace se considerará pendiente mientras no se compruebe mediante PR-06.
9. **Configuración y notificaciones:** mostraremos los ajustes de brillo, transmisión y notificaciones, provocaremos algunos eventos para observar los patrones sonoros y hápticos, y consultaremos el panel de sensores.
10. **Cierre:** resumiremos los resultados de las pruebas, las limitaciones del prototipo y los requisitos que queden pendientes. Finalmente dejaremos el dispositivo disponible para que el profesor pueda inspeccionarlo.

Como respaldo ante una posible falla durante la demostración en vivo, procuraremos tener un video grabado previamente en el que se pueda observar el funcionamiento del dispositivo e identificar la configuración utilizada.

### Logística necesaria para la sustentación

Para realizar la demostración necesitamos contar con los siguientes elementos:

- Pipboy con las celdas NiMH cargadas y una fuente de alimentación de respaldo compatible, además de un cargador adecuado para las celdas y un cable USB para programación o alimentación cuando corresponda.
- Un celular con una aplicación BLE previamente instalada y probada. En caso de realizar la prueba de seguridad, necesitaremos un segundo receptor.
- Instrumentos de referencia, resistencias para las pruebas de GSR y registros de tiempo que podamos consultar durante la sustentación.
- Video de respaldo disponible sin conexión y evidencias de las pruebas realizadas, indicando la versión del firmware.
- Asignación previa de roles entre los integrantes y un ensayo completo de la demostración para detectar posibles fallas y verificar los tiempos.
