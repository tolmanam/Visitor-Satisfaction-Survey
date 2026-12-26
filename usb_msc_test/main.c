#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "pio_usb.h"
#include "tusb.h"
#include "ff.h"

#define WS2812_PIN 16u
#define WS2812_FREQ 800000u
// TinyUSB hcd_pio_usb.c maps PIO-USB to roothub port 1 (RHPORT_OFFSET = 1)
#define BOARD_TUH_RHPORT 1

typedef enum {
    APP_WAITING = 0,
    APP_OK,
    APP_ERROR,
} app_state_t;

static app_state_t s_app_state = APP_WAITING;
static bool s_hello_written = false;
static absolute_time_t s_next_write_attempt;

extern void usb_msc_set_ready(uint8_t dev_addr, bool ready);
extern bool usb_msc_is_ready(void);

static const uint16_t ws2812_program_instructions[] = {
    0x6221, 0x1123, 0x1400, 0xa442,
};

static const struct pio_program ws2812_program = {
    .instructions = ws2812_program_instructions,
    .length = 4,
    .origin = -1,
};

static inline uint32_t urgb_u32(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)(r) << 8) | ((uint32_t)(g) << 16) | (uint32_t)(b);
}

static void ws2812_init(PIO pio, uint sm, uint pin, float freq) {
    pio_gpio_init(pio, pin);
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);

    uint offset = pio_add_program(pio, &ws2812_program);
    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_wrap(&c, offset, offset + 3);
    sm_config_set_sideset(&c, 1, false, false);
    sm_config_set_sideset_pins(&c, pin);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    float div = clock_get_hz(clk_sys) / (freq * 10.0f);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

static inline void ws2812_put(PIO pio, uint sm, uint32_t color) {
    pio_sm_put_blocking(pio, sm, color << 8u);
}

static bool write_hello_txt(void) {
    FATFS fs;
    FIL fil;
    UINT bw = 0;

    FRESULT fr = f_mount(&fs, "", 1);
    if (fr != FR_OK) {
        printf("f_mount failed: %d\n", fr);
        return false;
    }

    fr = f_open(&fil, "hello.txt", FA_WRITE | FA_OPEN_ALWAYS);
    if (fr != FR_OK) {
        printf("f_open failed: %d\n", fr);
        f_mount(NULL, "", 0);
        return false;
    }

    bool ok = false;
    fr = f_lseek(&fil, f_size(&fil));
    if (fr != FR_OK) {
        printf("f_lseek failed: %d\n", fr);
    } else {
        const char *msg = "hello world from RP2350-USB-A\r\n";
        UINT len = (UINT)strlen(msg);
        fr = f_write(&fil, msg, len, &bw);
        if (fr == FR_OK && bw == len) {
            fr = f_sync(&fil);
            if (fr == FR_OK) {
                ok = true;
            } else {
                printf("f_sync failed: %d\n", fr);
            }
        } else {
            printf("f_write failed: %d (bw=%u)\n", fr, bw);
        }
    }

    FRESULT close_fr = f_close(&fil);
    if (close_fr != FR_OK) {
        printf("f_close failed: %d\n", close_fr);
        ok = false;
    }
    f_mount(NULL, "", 0);

    if (ok) {
        printf("Wrote %u bytes to hello.txt\n", bw);
    }
    return ok;
}

void tuh_msc_mount_cb(uint8_t dev_addr) {
    printf("MSC mounted dev=%u blocks=%lu block_size=%lu\n",
           dev_addr,
           (unsigned long)tuh_msc_get_block_count(dev_addr, 0),
           (unsigned long)tuh_msc_get_block_size(dev_addr, 0));
    usb_msc_set_ready(dev_addr, true);
    s_next_write_attempt = make_timeout_time_ms(200);
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
    printf("MSC unmounted dev=%u\n", dev_addr);
    usb_msc_set_ready(dev_addr, false);
    s_hello_written = false;
    s_app_state = APP_WAITING;
}

int main(void) {
    // PIO-USB requires clk_sys to be a multiple of 12 MHz (RP2350 defaults to 150 MHz).
    set_sys_clock_khz(120000, true);
    stdio_init_all();

    PIO led_pio = pio1;
    uint led_sm = 0;
    ws2812_init(led_pio, led_sm, WS2812_PIN, WS2812_FREQ);
    ws2812_put(led_pio, led_sm, urgb_u32(0, 0, 16));

    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = 12; // GP12 = D+, GP13 = D- on RP2350-USB-A
    bool ok = tuh_configure(BOARD_TUH_RHPORT, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    ok = ok && tuh_init(BOARD_TUH_RHPORT);
    if (!ok) {
        s_app_state = APP_ERROR;
    }

    s_next_write_attempt = nil_time;
    absolute_time_t next_blink = make_timeout_time_ms(500);
    bool led_on = false;

    while (true) {
        tuh_task();

        if (usb_msc_is_ready() && !s_hello_written && time_reached(s_next_write_attempt)) {
            ws2812_put(led_pio, led_sm, urgb_u32(16, 12, 0)); // amber while writing
            if (write_hello_txt()) {
                s_hello_written = true;
                s_app_state = APP_OK;
            } else {
                s_app_state = APP_ERROR;
                s_next_write_attempt = make_timeout_time_ms(500);
            }
        }

        if (time_reached(next_blink)) {
            led_on = !led_on;
            uint32_t color = 0;
            uint32_t interval_ms = 500;
            if (led_on) {
                if (s_app_state == APP_OK) {
                    color = urgb_u32(0, 16, 0);      // green = hello.txt synced
                } else if (s_app_state == APP_ERROR) {
                    color = urgb_u32(16, 0, 0);      // red = init or FatFS error
                    interval_ms = 150;
                } else {
                    color = urgb_u32(0, 0, 16);      // blue = waiting for drive
                }
            } else if (s_app_state == APP_ERROR) {
                interval_ms = 150;
            }
            ws2812_put(led_pio, led_sm, color);
            next_blink = make_timeout_time_ms(interval_ms);
        }
    }
}
