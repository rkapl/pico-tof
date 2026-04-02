cmake_minimum_required(VERSION 3.13)

set(PICO_SDK_PATH "/home/roman/projects/pico-sdk")
set(PICO_BOARD waveshare_rp2040_zero)

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(i2c_tof C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(i2c_tof
    src/main.cpp
    VL53L4CD/src/platform.cpp
    VL53L4CD/src/vl53l4cd_api.cpp
    VL53L4CD/src/vl53l4cd_calibration.cpp
)

set_target_properties(i2c_tof PROPERTIES
    OUTPUT_NAME i2c-tof
)

target_link_libraries(i2c_tof
    pico_stdlib
    pico_time
    pico_status_led
    hardware_i2c
)

target_include_directories(i2c_tof PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/src/compat
    ${CMAKE_CURRENT_LIST_DIR}/VL53L4CD/src
)

pico_enable_stdio_uart(i2c_tof 0)
pico_enable_stdio_usb(i2c_tof 1)

pico_add_extra_outputs(i2c_tof)
