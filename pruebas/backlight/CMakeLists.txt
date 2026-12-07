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

project(backlight_test C CXX ASM)

pico_sdk_init()

add_executable(backlight_test
               main.c
               eventos.c
)

pico_set_program_name(backlight_test "backlight_test")
pico_set_program_version(backlight_test "0.1")

# Salida por USB (solo para esta prueba)
pico_enable_stdio_uart(backlight_test 0)
pico_enable_stdio_usb(backlight_test 1)

target_link_libraries(backlight_test
        pico_stdlib
        hardware_gpio)

target_include_directories(backlight_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})

pico_add_extra_outputs(backlight_test)
