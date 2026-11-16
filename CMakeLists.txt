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
set(sdkVersion 2.3.0)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(ssb-modulatie C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(ssb-modulatie ssb-modulatie.c )

pico_set_program_name(ssb-modulatie "ssb-modulatie")
pico_set_program_version(ssb-modulatie "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(ssb-modulatie 0)
pico_enable_stdio_usb(ssb-modulatie 0)

# Add the standard library to the build
target_link_libraries(ssb-modulatie
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(ssb-modulatie PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(ssb-modulatie)

# Tweede programma: AM-modulatie voorbeeld (1 kHz sinus op 40 kHz blokgolf)

add_executable(am-modulatie am-modulatie.c )

pico_set_program_name(am-modulatie "am-modulatie")
pico_set_program_version(am-modulatie "0.1")

pico_enable_stdio_uart(am-modulatie 0)
pico_enable_stdio_usb(am-modulatie 1)

target_link_libraries(am-modulatie
        pico_stdlib
        hardware_pwm)

target_include_directories(am-modulatie PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(am-modulatie)

