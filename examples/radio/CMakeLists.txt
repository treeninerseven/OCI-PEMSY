cmake_minimum_required(VERSION 3.16)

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
