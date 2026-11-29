cmake_minimum_required(VERSION 3.16)

option(COURSE_HOST_TESTS "Build chapter 10 protocol tests without Pico hardware" OFF)
if(COURSE_HOST_TESTS)
    project(course_radio_tests C)
    set(CMAKE_C_STANDARD 11)
    enable_testing()
    add_executable(test_transceiver tests/test_transceiver.c transceiver.c)
    target_include_directories(test_transceiver PRIVATE tests/stubs .)
    target_compile_options(test_transceiver PRIVATE -Wall -Wextra -Werror -UNDEBUG)
    add_test(NAME completion_interrupts COMMAND test_transceiver)
    return()
endif()

if(NOT PICO_SDK_PATH AND DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
set(PICO_BOARD pico CACHE STRING "Course RP2040 Pico")
set(PICO_NO_PICOTOOL 1)
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(radio_spi C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_library(course_spi SPI.c)
target_include_directories(course_spi PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_compile_options(course_spi PRIVATE -Wall -Wextra -Werror)
target_link_libraries(course_spi PUBLIC pico_stdlib hardware_spi)

set(COURSE_GROUP 1 CACHE STRING "Course frequency group (1..6)")
if(NOT COURSE_GROUP MATCHES "^[1-6]$")
    message(FATAL_ERROR "COURSE_GROUP must be 1 through 6")
endif()
math(EXPR COURSE_FREQUENCY_HZ "869800000 + (${COURSE_GROUP} - 1) * 20000")
add_library(course_rfm rfm69c.c)
target_link_libraries(course_rfm PUBLIC course_spi)
target_compile_options(course_rfm PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(course_rfm PRIVATE COURSE_FREQUENCY_HZ=${COURSE_FREQUENCY_HZ}ULL)

add_library(course_transceiver transceiver.c)
target_link_libraries(course_transceiver PUBLIC course_rfm hardware_sync)
target_compile_options(course_transceiver PRIVATE -Wall -Wextra -Werror)

add_executable(radio_spi_test spi_test.c ../lcd/lcd.c ../led_beacon/led.c)
target_include_directories(radio_spi_test PRIVATE ../lcd ../led_beacon)
target_compile_options(radio_spi_test PRIVATE -Wall -Wextra -Werror)
target_link_libraries(radio_spi_test PRIVATE course_rfm hardware_pwm)
pico_enable_stdio_usb(radio_spi_test 1)
pico_enable_stdio_uart(radio_spi_test 0) # GPIO0/1 belong to the LCD.
pico_add_extra_outputs(radio_spi_test)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(TARGET radio_spi_test POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/../../tools/bin_to_uf2.py
        ${CMAKE_CURRENT_BINARY_DIR}/radio_spi_test.bin
        ${CMAKE_CURRENT_BINARY_DIR}/radio_spi_test.uf2
    VERBATIM)
