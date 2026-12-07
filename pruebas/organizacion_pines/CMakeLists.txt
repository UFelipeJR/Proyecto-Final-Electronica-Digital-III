# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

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

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Lab-SDK C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(Lab-SDK 
                main.c
                eventos.c
                caminata/buffer.c
                config.c
                drivers/encoder.c
                drivers/i2c_irq.c
                drivers/bmi160.c
                drivers/ina226.c
                drivers/ili9488.c
                interfaz/fuente.c
                caminata/pasos.c
                interfaz/pantalla.c
                caminata/sesion.c
                caminata/marcha.c
                energia.c
                bateria.c
                potencia.c
                drivers/uart_log.c
                reloj.c
                apagado.c
                )

pico_set_program_name(Lab-SDK "Lab-SDK")
pico_set_program_version(Lab-SDK "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Lab-SDK 0)
pico_enable_stdio_usb(Lab-SDK 1)

# Add the standard library to the build
target_link_libraries(Lab-SDK
        pico_stdlib
        hardware_i2c
        hardware_spi
        hardware_dma
        hardware_clocks
        hardware_pll)

# Add the standard include files to the build
target_include_directories(Lab-SDK PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(Lab-SDK)

