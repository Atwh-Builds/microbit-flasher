cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2 CACHE STRING "Board type")
include(pico_sdk_import.cmake)

project(microbit_flasher C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_executable(microbit_flasher
    src/main.c
    src/oled.c
    src/sd_spi.c
    src/usb_disk.c
    src/diskio.c
    lib/fatfs/ff.c
    lib/fatfs/ffsystem.c
    lib/fatfs/ffunicode.c
)

target_include_directories(microbit_flasher PRIVATE src lib/fatfs)
target_link_libraries(microbit_flasher PRIVATE
    pico_stdlib hardware_spi hardware_i2c tinyusb_host)

# The native USB port is the USB host, so logs go to UART0 (GP0/GP1)
pico_enable_stdio_usb(microbit_flasher 0)
pico_enable_stdio_uart(microbit_flasher 1)

pico_add_extra_outputs(microbit_flasher)
