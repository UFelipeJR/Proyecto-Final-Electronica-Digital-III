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

project(encoder_test C CXX ASM)

pico_sdk_init()

add_executable(encoder_test
               main.c
               eventos.c
               encoder.c
)

pico_set_program_name(encoder_test "encoder_test")
pico_set_program_version(encoder_test "0.1")

# Salida por USB (solo para esta prueba)
pico_enable_stdio_uart(encoder_test 0)
pico_enable_stdio_usb(encoder_test 1)

target_link_libraries(encoder_test
        pico_stdlib
        hardware_gpio
        hardware_irq)

target_include_directories(encoder_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})

pico_add_extra_outputs(encoder_test)
