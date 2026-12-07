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

project(panel_sensores C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(panel_sensores
                main.c
                eventos.c
                panel.c
                caminata/buffer.c
                drivers/encoder.c
                drivers/i2c_irq.c
                drivers/bmi160.c
                drivers/ina226.c
                drivers/max30102.c
                drivers/mlx90614.c
                drivers/ds3231.c
                drivers/actuadores.c
                drivers/gsr.c
                drivers/hc08.c
                drivers/ili9488.c
                interfaz/fuente.c
                )

pico_set_program_name(panel_sensores "panel_sensores")
pico_set_program_version(panel_sensores "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(panel_sensores 0)
pico_enable_stdio_usb(panel_sensores 1)

# Add the standard library to the build
target_link_libraries(panel_sensores
        pico_stdlib
        hardware_i2c
        hardware_spi
        hardware_uart
        hardware_pwm
        hardware_dma
        hardware_clocks
        hardware_pll)

# Add the standard include files to the build
target_include_directories(panel_sensores PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# El SDK admite 4 handlers compartidos por IRQ y aqui hay 5 en IO_IRQ_BANK0
# (encoder x2, BMI160, MAX30102, STATE del HC-08): el quinto hacia panic al arrancar.
target_compile_definitions(panel_sensores PRIVATE PICO_MAX_SHARED_IRQ_HANDLERS=8)

pico_add_extra_outputs(panel_sensores)

