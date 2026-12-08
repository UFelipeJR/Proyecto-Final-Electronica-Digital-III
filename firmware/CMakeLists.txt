cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(pipboy C CXX ASM)

pico_sdk_init()

add_executable(pipboy
                main.c
                eventos.c
                caminata/buffer.c
                caminata/pasos.c
                caminata/marcha.c
                drivers/encoder.c
                drivers/i2c_irq.c
                drivers/bmi160.c
                drivers/giro.c
                drivers/ina226.c
                drivers/max30102.c
                drivers/mlx90614.c
                drivers/ds3231.c
                drivers/gsr.c
                drivers/actuadores.c
                drivers/ili9488.c
                interfaz/fuente.c
                interfaz/figura.c
                interfaz/estres.c
                interfaz/colores.c
                interfaz/iconos.c
                interfaz/fondo.c
                interfaz/pantalla.c
                interfaz/inicio.c
                interfaz/menu.c
                interfaz/panel_sensores.c
                interfaz/ajuste_hora.c
                interfaz/interfaz.c
                datos.c
                bateria.c
                fisio.c
                spo2.c
                movimiento.c
                senal_ble.c
                alerta_bat.c
                bajo_consumo.c
                trama.c
                vigilante.c
                ble_tx.c
                sensores.c
                )

pico_set_program_name(pipboy "pipboy")
pico_set_program_version(pipboy "0.1")

pico_enable_stdio_uart(pipboy 0)
pico_enable_stdio_usb(pipboy 1)

target_link_libraries(pipboy
        pico_stdlib
        hardware_i2c
        hardware_spi
        hardware_pwm
        hardware_clocks
        hardware_dma
        hardware_watchdog
        hardware_uart
        hardware_irq)

target_include_directories(pipboy PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_BINARY_DIR}/gen)

# Hora de compilacion para el RTC: se regenera en cada compilacion (hora_build.h) y solo cambia si pasó un minuto.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/gen)
execute_process(COMMAND ${CMAKE_COMMAND} -DSALIDA=${CMAKE_CURRENT_BINARY_DIR}/gen/hora_build.h -P ${CMAKE_CURRENT_LIST_DIR}/hora_build.cmake)
add_custom_target(hora_build ALL
        COMMAND ${CMAKE_COMMAND} -DSALIDA=${CMAKE_CURRENT_BINARY_DIR}/gen/hora_build.h -P ${CMAKE_CURRENT_LIST_DIR}/hora_build.cmake
        BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/gen/hora_build.h)
add_dependencies(pipboy hora_build)

# Los handlers compartidos salen de una sola tabla para todas las IRQ. Ocupan lugar: USB (stdio_usb y TinyUSB, 2) y
# 7 de GPIO en IO_IRQ_BANK0 (encoder x2, IMU, MAX30102, INA226, DS3231 y STATE del HC-08) = 9. Con 8 el noveno
# provocaba un panic al arrancar y la pantalla quedaba en negro. Se dejan 12 para tener margen.
target_compile_definitions(pipboy PRIVATE PICO_MAX_SHARED_IRQ_HANDLERS=12)

pico_add_extra_outputs(pipboy)
