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

project(i2c_scanner C CXX ASM)

pico_sdk_init()

add_executable(i2c_scanner
               main.c
               eventos.c
               i2c_scan.c
)

pico_set_program_name(i2c_scanner "i2c_scanner")
pico_set_program_version(i2c_scanner "0.1")

# Salida por USB (solo para esta prueba)
pico_enable_stdio_uart(i2c_scanner 0)
pico_enable_stdio_usb(i2c_scanner 1)

target_link_libraries(i2c_scanner
        pico_stdlib
        hardware_i2c
        hardware_irq)

target_include_directories(i2c_scanner PRIVATE ${CMAKE_CURRENT_LIST_DIR})

pico_add_extra_outputs(i2c_scanner)
