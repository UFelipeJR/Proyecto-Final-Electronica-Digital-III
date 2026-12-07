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
                drivers/encoder.c
                drivers/ili9488.c
                interfaz/fuente.c
                interfaz/figura.c
                interfaz/colores.c
                interfaz/iconos.c
                interfaz/fondo.c
                interfaz/pantalla.c
                interfaz/inicio.c
                interfaz/menu.c
                interfaz/interfaz.c
                datos.c
                )

pico_set_program_name(pipboy "pipboy")
pico_set_program_version(pipboy "0.1")

pico_enable_stdio_uart(pipboy 0)
pico_enable_stdio_usb(pipboy 1)

target_link_libraries(pipboy
        pico_stdlib
        hardware_spi
        hardware_dma
        hardware_irq)

target_include_directories(pipboy PRIVATE ${CMAKE_CURRENT_LIST_DIR})

# Los sensores que se sumen despues comparten IO_IRQ_BANK0: el SDK admite 4 handlers por defecto.
target_compile_definitions(pipboy PRIVATE PICO_MAX_SHARED_IRQ_HANDLERS=8)

pico_add_extra_outputs(pipboy)
