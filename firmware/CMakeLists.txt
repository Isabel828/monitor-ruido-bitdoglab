cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(PICO_BOARD pico_w CACHE STRING "Placa (BitDogLab usa Raspberry Pi Pico W)")

include(pico_sdk_import.cmake)

project(monitor_ruido C CXX ASM)

pico_sdk_init()

add_executable(monitor_ruido
    src/main.c
    src/microfone.c
    src/matriz_led.c
    src/display_oled.c
    src/buzzer.c
    src/nivel_sonoro.c
)

pico_generate_pio_header(monitor_ruido ${CMAKE_CURRENT_LIST_DIR}/src/ws2812.pio)

target_include_directories(monitor_ruido PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)

target_link_libraries(monitor_ruido
    pico_stdlib
    hardware_adc
    hardware_i2c
    hardware_pio
    hardware_pwm
    m
)

target_compile_options(monitor_ruido PRIVATE -Wall -Wextra)

pico_set_program_name(monitor_ruido "Monitor de Ruido BitDogLab")
pico_set_program_version(monitor_ruido "1.1")

pico_enable_stdio_usb(monitor_ruido 1)
pico_enable_stdio_uart(monitor_ruido 0)

pico_add_extra_outputs(monitor_ruido)
