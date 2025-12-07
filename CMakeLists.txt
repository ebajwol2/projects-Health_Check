cmake_minimum_required(VERSION 3.13)

# Include pico_sdk_import.cmake from the Pico SDK
include(pico_sdk_import.cmake)

project(health_monitor)

# Initialize the Pico SDK
pico_sdk_init()

# Add source files
add_executable(health_monitor
    src/main.c
    src/ADXL345.c
    src/max30102.c
    src/MAX30205.c
    src/tft_display.c
    src/chardisp.c
)

# Include directories
target_include_directories(health_monitor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(health_monitor 
    pico_stdlib
    hardware_i2c
    hardware_spi
    hardware_gpio
    hardware_irq
    hardware_timer
    pico_time
)

# Enable USB output
pico_enable_stdio_usb(health_monitor 1)
pico_enable_stdio_uart(health_monitor 0)

# Create map/bin/hex/uf2 file
pico_add_extra_outputs(health_monitor)

