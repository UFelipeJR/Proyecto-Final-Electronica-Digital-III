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

project(max30102_test C CXX ASM)

pico_sdk_init()

add_executable(max30102_test
               main.c
               eventos.c
               i2c_irq.c
               max30102.c
)

pico_set_program_name(max30102_test "max30102_test")
pico_set_program_version(max30102_test "0.1")

# Salida por USB (solo para esta prueba)
pico_enable_stdio_uart(max30102_test 0)
pico_enable_stdio_usb(max30102_test 1)

target_link_libraries(max30102_test
        pico_stdlib
        hardware_i2c
        hardware_gpio
        hardware_irq)

target_include_directories(max30102_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})

pico_add_extra_outputs(max30102_test)
