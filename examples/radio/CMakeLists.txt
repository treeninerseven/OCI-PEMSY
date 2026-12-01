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
    add_executable(test_driver tests/test_driver.c rfm69c.c)
    target_include_directories(test_driver PRIVATE tests/stubs .)
    target_compile_definitions(test_driver PRIVATE COURSE_FREQUENCY_HZ=869840000ULL)
    target_compile_options(test_driver PRIVATE -Wall -Wextra -Werror -UNDEBUG)
    add_test(NAME radio_packets COMMAND test_driver)
    add_executable(test_messenger tests/test_messenger.c)
    target_include_directories(test_messenger PRIVATE tests/stubs . ../lcd ../led_beacon ../pwm_encoder)
    target_compile_definitions(test_messenger PRIVATE COURSE_NODE_ADDRESS=1 COURSE_RECIPIENT=2)
    target_compile_options(test_messenger PRIVATE -Wall -Wextra -Werror -UNDEBUG)
    add_test(NAME messenger_workflow COMMAND test_messenger)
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

set(COURSE_NODE_ADDRESS 1 CACHE STRING "Local node address (1..254)")
set(COURSE_RECIPIENT 2 CACHE STRING "Recipient (1..254 or 255 broadcast)")
foreach(setting COURSE_NODE_ADDRESS COURSE_RECIPIENT)
    if(NOT "${${setting}}" MATCHES "^[0-9]+$")
        message(FATAL_ERROR "${setting} must be an integer")
    endif()
endforeach()
if(COURSE_NODE_ADDRESS LESS 1 OR COURSE_NODE_ADDRESS GREATER 254 OR
   COURSE_RECIPIENT LESS 1 OR COURSE_RECIPIENT GREATER 255 OR
   COURSE_NODE_ADDRESS EQUAL COURSE_RECIPIENT)
    message(FATAL_ERROR "Choose distinct local/recipient addresses in range")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_executable(radio_nss_toggle nss_toggle.c)
target_link_libraries(radio_nss_toggle PRIVATE pico_stdlib)
target_compile_options(radio_nss_toggle PRIVATE -Wall -Wextra -Werror)
pico_enable_stdio_usb(radio_nss_toggle 0)
pico_enable_stdio_uart(radio_nss_toggle 0)
pico_add_extra_outputs(radio_nss_toggle)
add_custom_command(TARGET radio_nss_toggle POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bin_to_uf2.py
        ${CMAKE_CURRENT_BINARY_DIR}/radio_nss_toggle.bin
        ${CMAKE_CURRENT_BINARY_DIR}/radio_nss_toggle.uf2
    VERBATIM)

function(add_radio_firmware target source)
    add_executable(${target} ${source} ../lcd/lcd.c ../led_beacon/led.c)
    target_include_directories(${target} PRIVATE ../lcd ../led_beacon)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    target_compile_definitions(${target} PRIVATE
        COURSE_NODE_ADDRESS=${COURSE_NODE_ADDRESS} COURSE_RECIPIENT=${COURSE_RECIPIENT})
    target_link_libraries(${target} PRIVATE course_transceiver hardware_pwm)
    pico_enable_stdio_usb(${target} 1)
    pico_enable_stdio_uart(${target} 0) # GPIO0/1 belong to the LCD.
    pico_add_extra_outputs(${target})
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bin_to_uf2.py
            ${CMAKE_CURRENT_BINARY_DIR}/${target}.bin
            ${CMAKE_CURRENT_BINARY_DIR}/${target}.uf2
        VERBATIM)
endfunction()

add_executable(board_gpio_diagnostic gpio_diagnostic.c)
target_link_libraries(board_gpio_diagnostic PRIVATE course_spi)
target_compile_options(board_gpio_diagnostic PRIVATE -Wall -Wextra -Werror)
pico_enable_stdio_usb(board_gpio_diagnostic 1)
pico_enable_stdio_uart(board_gpio_diagnostic 0)
pico_add_extra_outputs(board_gpio_diagnostic)
add_custom_command(TARGET board_gpio_diagnostic POST_BUILD
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/bin_to_uf2.py
        ${CMAKE_CURRENT_BINARY_DIR}/board_gpio_diagnostic.bin
        ${CMAKE_CURRENT_BINARY_DIR}/board_gpio_diagnostic.uf2
    VERBATIM)

add_radio_firmware(radio_spi_test spi_test.c)
add_radio_firmware(radio_tx_test tx_test.c)
add_radio_firmware(radio_rx_test rx_test.c)
add_radio_firmware(radio_messenger main.c)
target_sources(radio_messenger PRIVATE ../pwm_encoder/encoder.c)
target_include_directories(radio_messenger PRIVATE ../pwm_encoder)
target_compile_definitions(radio_messenger PRIVATE ENCODER_LONG_PRESS_MS=3000)
