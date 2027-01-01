cmake_minimum_required(VERSION 3.13)
include(pico_sdk_import.cmake)

project(usb_msc_test C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_subdirectory(third_party/Pico-PIO-USB pio_usb)

set(FATFS_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/fatfs)
if(EXISTS ${FATFS_DIR}/source/ff.c)
    set(FATFS_SRC_DIR ${FATFS_DIR}/source)
else()
    set(FATFS_SRC_DIR ${FATFS_DIR})
endif()

set(TINYUSB_PIO_USB_HCD
    ${PICO_SDK_PATH}/lib/tinyusb/src/portable/raspberrypi/pio_usb/hcd_pio_usb.c
)

add_executable(usb_msc_test
    main.c
    diskio.c
    gps.c
    audio.c
    ups.c
    ${FATFS_SRC_DIR}/ff.c
    ${FATFS_SRC_DIR}/ffsystem.c
    ${FATFS_SRC_DIR}/ffunicode.c
    ${TINYUSB_PIO_USB_HCD}
)

target_compile_definitions(usb_msc_test PRIVATE
    PIO_USB_DP_PIN_DEFAULT=12
    PIO_USB_USE_TINYUSB
)

target_include_directories(usb_msc_test PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${FATFS_SRC_DIR}
)

target_link_libraries(usb_msc_test
    pico_stdlib
    hardware_pio
    hardware_uart
    hardware_pwm
    hardware_i2c
    pico_pio_usb
    tinyusb_host
)

pico_enable_stdio_usb(usb_msc_test 0)
pico_enable_stdio_uart(usb_msc_test 0)

pico_add_extra_outputs(usb_msc_test)
