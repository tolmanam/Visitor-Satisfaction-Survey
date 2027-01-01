#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "pio_usb.h"
#include "tusb.h"
#include "ff.h"
#include "gps.h"
#include "audio.h"
#include "ups.h"

#define WS2812_PIN        16u
#define WS2812_FREQ       800000u
#define EXT_LED_PIN       28u   // Carrier PCB v1.9 LED5_GP28 (active-HIGH)
// TinyUSB hcd_pio_usb.c maps PIO-USB to roothub port 1 (RHPORT_OFFSET = 1)
#define BOARD_TUH_RHPORT  1
#define LOG_FILENAME      "TESTLOG.CSV"
#define DIAG_FILENAME     "UPSDIAG.CSV"
#define LOG_INTERVAL_MS   3000u
#define RETRY_INTERVAL_MS 500u
#define MOUNT_SETTLE_MS   200u

typedef enum {
    APP_WAITING = 0,
    APP_OK,
    APP_ERROR,
} app_state_t;

static app_state_t s_app_state = APP_WAITING;
static uint32_t s_line_seq = 1u;
static absolute_time_t s_next_action;
// Keep FatFS objects out of the 2 KB default RP2350 stack
static FATFS s_fs;
static FIL s_fil;
static uint32_t s_err_count = 0u;
static const char *s_last_err_step = "";
static int s_last_err_code = 0;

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
    // Verified on hardware (Dec 30-31, 2026): this RP2350-USB-A's onboard WS2812B-0807 is RGB order.
    // (GRB showed APP_OK green as red and amber write pulses as yellow-green while err_count=0.)
    return ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b);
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

static void format_coord(char *buf, size_t buf_len, double deg, bool valid) {
    if (!valid) {
        buf[0] = '\0';
        return;
    }
    bool neg = deg < 0.0;
    double abs_deg = neg ? -deg : deg;
    uint32_t whole = (uint32_t)abs_deg;
    uint32_t frac = (uint32_t)((abs_deg - (double)whole) * 1000000.0 + 0.5);
    if (frac >= 1000000u) {
        whole++;
        frac -= 1000000u;
    }
    if (whole == 0u && frac == 0u) {
        neg = false;
    }
    snprintf(buf, buf_len, "%s%lu.%06lu",
             neg ? "-" : "",
             (unsigned long)whole,
             (unsigned long)frac);
}

static void record_fs_error(const char *step, int code) {
    s_err_count++;
    s_last_err_step = step;
    s_last_err_code = code;
}

static bool append_csv_file(const char *filename, const char *header, const char *row) {
    static char s_payload[384];
    UINT bw = 0;

    FRESULT fr = f_open(&s_fil, filename, FA_READ | FA_WRITE | FA_OPEN_ALWAYS);
    if (fr != FR_OK) {
        printf("f_open %s failed: %d\n", filename, fr);
        record_fs_error("open", (int)fr);
        return false;
    }

    bool ok = false;
    bool need_leading_crlf = false;
    FSIZE_t fsize = f_size(&s_fil);

    // If a prior power cut truncated the last line, start the next record on a clean line.
    if (fsize > 0) {
        fr = f_lseek(&s_fil, fsize - 1);
        if (fr == FR_OK) {
            uint8_t last_byte = '\n';
            UINT br = 0;
            fr = f_read(&s_fil, &last_byte, 1, &br);
            if (fr == FR_OK && br == 1 && last_byte != '\n') {
                need_leading_crlf = true;
            }
        }
        if (fr == FR_OK) {
            fr = f_lseek(&s_fil, fsize);
        }
    }

    if (fr != FR_OK) {
        printf("f_lseek %s failed: %d\n", filename, fr);
        record_fs_error("seek", (int)fr);
    } else {
        // Single f_write() for header+row on a new file avoids leaving a header-only file
        int written = snprintf(
            s_payload,
            sizeof(s_payload),
            "%s%s%s",
            (fsize == 0) ? header : "",
            need_leading_crlf ? "\r\n" : "",
            row);
        if (written > 0 && (size_t)written < sizeof(s_payload)) {
            UINT len = (UINT)written;
            fr = f_write(&s_fil, s_payload, len, &bw);
            if (fr == FR_OK && bw == len) {
                ok = true;
            } else {
                printf("f_write %s failed: %d (bw=%u)\n", filename, fr, bw);
                record_fs_error("write", (int)fr);
            }
        } else {
            printf("snprintf %s failed: %d\n", filename, written);
            record_fs_error("fmt", written);
        }
    }

    // f_close() flushes cached data, updates FAT/directory, and calls disk_ioctl(CTRL_SYNC).
    // Skipping a redundant f_sync() right before f_close() halves metadata writes.
    FRESULT close_fr = f_close(&s_fil);
    if (close_fr != FR_OK) {
        printf("f_close %s failed: %d\n", filename, close_fr);
        record_fs_error("close", (int)close_fr);
        ok = false;
    }
    return ok;
}

static bool write_log_row(const char *audio_name, const gps_data_t *gps, const ups_data_t *ups) {
    static const char *const log_header =
        "seq,audio,utc_date,utc_time,latitude,longitude,fix_status,fix_quality,sats,sentences,uptime_ms,ups_ok,ups_v,ups_ma,ups_mw,ups_pct,err_count,last_err\r\n";
    static const char *const diag_header =
        "seq,utc_date,utc_time,uptime_ms,ups_ok,step,ret,detail,err_count,sda_idle,scl_idle,sda_post,scl_post,scan_count,scan_addrs,scan_timeout,bus_mv,current_ma,overflow\r\n";
    static char s_row[256];

    FRESULT fr = f_mount(&s_fs, "", 1);
    if (fr != FR_OK) {
        printf("f_mount failed: %d\n", fr);
        record_fs_error("mount", (int)fr);
        return false;
    }

    char lat_buf[20];
    char lon_buf[20];
    format_coord(lat_buf, sizeof(lat_buf), gps->latitude, gps->has_pos);
    format_coord(lon_buf, sizeof(lon_buf), gps->longitude, gps->has_pos);

    char err_buf[24];
    if (s_err_count > 0u) {
        snprintf(err_buf, sizeof(err_buf), "%s:%d", s_last_err_step, s_last_err_code);
    } else {
        err_buf[0] = '\0';
    }

    char ups_v_buf[12] = "";
    char ups_ma_buf[12] = "";
    char ups_mw_buf[12] = "";
    char ups_pct_buf[8] = "";
    if (ups->ok) {
        snprintf(ups_v_buf, sizeof(ups_v_buf), "%u.%03u",
                 (unsigned)(ups->bus_mv / 1000u),
                 (unsigned)(ups->bus_mv % 1000u));
        snprintf(ups_ma_buf, sizeof(ups_ma_buf), "%ld", (long)ups->current_ma);
        snprintf(ups_mw_buf, sizeof(ups_mw_buf), "%ld", (long)ups->power_mw);
        snprintf(ups_pct_buf, sizeof(ups_pct_buf), "%u", (unsigned)ups->pct);
    }

    uint32_t uptime_ms = to_ms_since_boot(get_absolute_time());
    bool ok = false;

    int log_n = snprintf(
        s_row,
        sizeof(s_row),
        "%lu,%s,%s,%s,%s,%s,%c,%u,%u,%lu,%lu,%u,%s,%s,%s,%s,%lu,%s\r\n",
        (unsigned long)s_line_seq,
        audio_name,
        gps->has_date ? gps->utc_date : "",
        gps->has_time ? gps->utc_time : "",
        lat_buf,
        lon_buf,
        gps->fix_status ? gps->fix_status : 'V',
        (unsigned)gps->fix_quality,
        (unsigned)gps->sats,
        (unsigned long)gps->sentences,
        (unsigned long)uptime_ms,
        ups->ok ? 1u : 0u,
        ups_v_buf,
        ups_ma_buf,
        ups_mw_buf,
        ups_pct_buf,
        (unsigned long)s_err_count,
        err_buf);
    if (log_n > 0 && (size_t)log_n < sizeof(s_row)) {
        ok = append_csv_file(LOG_FILENAME, log_header, s_row);
    } else {
        printf("snprintf log failed: %d\n", log_n);
        record_fs_error("fmt", log_n);
    }

    if (usb_msc_is_ready()) {
        int diag_n = snprintf(
            s_row,
            sizeof(s_row),
            "%lu,%s,%s,%lu,%u,%s,%d,0x%04X,%lu,%u,%u,%u,%u,%u,%s,%u,%u,%ld,%u\r\n",
            (unsigned long)s_line_seq,
            gps->has_date ? gps->utc_date : "",
            gps->has_time ? gps->utc_time : "",
            (unsigned long)uptime_ms,
            ups->ok ? 1u : 0u,
            ups->diag.step ? ups->diag.step : "",
            ups->diag.ret,
            (unsigned)ups->diag.detail,
            (unsigned long)ups->err_count,
            (unsigned)ups->diag.sda_idle,
            (unsigned)ups->diag.scl_idle,
            (unsigned)ups->diag.sda_post,
            (unsigned)ups->diag.scl_post,
            (unsigned)ups->diag.scan_count,
            ups->diag.scan_addrs,
            ups->diag.scan_timeout ? 1u : 0u,
            (unsigned)ups->bus_mv,
            (long)ups->current_ma,
            ups->overflow ? 1u : 0u);
        if (diag_n > 0 && (size_t)diag_n < sizeof(s_row)) {
            if (!append_csv_file(DIAG_FILENAME, diag_header, s_row)) {
                ok = false;
            }
        } else {
            printf("snprintf diag failed: %d\n", diag_n);
            record_fs_error("dfmt", diag_n);
            ok = false;
        }
    }

    f_mount(NULL, "", 0);

    if (ok) {
        s_err_count = 0u;
        s_last_err_step = "";
        s_last_err_code = 0;
    }
    return ok;
}

static absolute_time_t schedule_next_interval(absolute_time_t prev, uint32_t interval_ms) {
    absolute_time_t scheduled = delayed_by_ms(prev, interval_ms);
    absolute_time_t now = get_absolute_time();
    return (absolute_time_diff_us(now, scheduled) > 0)
               ? scheduled
               : make_timeout_time_ms(interval_ms);
}

void tuh_msc_mount_cb(uint8_t dev_addr) {
    printf("MSC mounted dev=%u blocks=%lu block_size=%lu\n",
           dev_addr,
           (unsigned long)tuh_msc_get_block_count(dev_addr, 0),
           (unsigned long)tuh_msc_get_block_size(dev_addr, 0));
    usb_msc_set_ready(dev_addr, true);
    // Write first row promptly after enumeration settles
    s_next_action = make_timeout_time_ms(MOUNT_SETTLE_MS);
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
    printf("MSC unmounted dev=%u\n", dev_addr);
    usb_msc_set_ready(dev_addr, false);
    s_app_state = APP_WAITING;
    s_next_action = make_timeout_time_ms(LOG_INTERVAL_MS);
}

int main(void) {
    // PIO-USB requires clk_sys to be a multiple of 12 MHz (RP2350 defaults to 150 MHz).
    set_sys_clock_khz(120000, true);
    stdio_init_all();

    gpio_init(EXT_LED_PIN);
    gpio_set_dir(EXT_LED_PIN, GPIO_OUT);
    gpio_put(EXT_LED_PIN, 0);

    PIO led_pio = pio1;
    uint led_sm = 0;
    ws2812_init(led_pio, led_sm, WS2812_PIN, WS2812_FREQ);
    ws2812_put(led_pio, led_sm, urgb_u32(0, 0, 16));

    gps_init();
    audio_init();
    ups_init();

    pio_usb_configuration_t pio_cfg = PIO_USB_DEFAULT_CONFIG;
    pio_cfg.pin_dp = 12; // GP12 = D+, GP13 = D- on RP2350-USB-A
    bool ok = tuh_configure(BOARD_TUH_RHPORT, TUH_CFGID_RPI_PIO_USB_CONFIGURATION, &pio_cfg);
    ok = ok && tuh_init(BOARD_TUH_RHPORT);
    if (!ok) {
        s_app_state = APP_ERROR;
    }

    s_next_action = make_timeout_time_ms(LOG_INTERVAL_MS);
    absolute_time_t next_blink = make_timeout_time_ms(500);
    bool led_on = false;

    while (true) {
        tuh_task();
        gps_task();
        audio_task();

        if (time_reached(s_next_action)) {
            if (usb_msc_is_ready()) {
                size_t audio_idx = audio_pick_random();
                const char *audio_name = audio_preset_name(audio_idx);
                const gps_data_t *gps = gps_get_data();
                ups_read();
                const ups_data_t *ups = ups_get_data();

                ws2812_put(led_pio, led_sm, urgb_u32(16, 12, 0)); // amber pulse while writing
                if (write_log_row(audio_name, gps, ups)) {
                    s_line_seq++;
                    s_app_state = APP_OK;
                    s_next_action = schedule_next_interval(s_next_action, LOG_INTERVAL_MS);
                    // Start audio after USB write so note timing stays crisp
                    audio_play_preset(audio_idx);
                    ws2812_put(led_pio, led_sm, urgb_u32(0, 16, 0));
                    gpio_put(EXT_LED_PIN, 0);
                    led_on = true;
                    next_blink = make_timeout_time_ms(500);
                } else if (usb_msc_is_ready()) {
                    s_app_state = APP_ERROR;
                    s_next_action = make_timeout_time_ms(RETRY_INTERVAL_MS);
                    ws2812_put(led_pio, led_sm, urgb_u32(16, 0, 0));
                    gpio_put(EXT_LED_PIN, 0);
                    led_on = true;
                    next_blink = make_timeout_time_ms(150);
                } else {
                    // Drive was unplugged mid-write; tuh_msc_umount_cb() already set APP_WAITING.
                    ws2812_put(led_pio, led_sm, urgb_u32(0, 0, 16));
                    gpio_put(EXT_LED_PIN, 0);
                    led_on = true;
                    next_blink = make_timeout_time_ms(500);
                }
            } else {
                // Still play random audio every 3 s even when no USB drive is mounted
                size_t audio_idx = audio_pick_random();
                audio_play_preset(audio_idx);
                s_next_action = schedule_next_interval(s_next_action, LOG_INTERVAL_MS);
            }
        }

        if (time_reached(next_blink)) {
            led_on = !led_on;
            uint32_t color = 0;
            uint32_t interval_ms = 500;
            if (led_on) {
                if (s_app_state == APP_OK) {
                    color = urgb_u32(0, 16, 0);      // green = logging OK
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
            // Alternate external LED (GP28) opposite the onboard WS2812 heartbeat
            gpio_put(EXT_LED_PIN, led_on ? 0 : 1);
            next_blink = make_timeout_time_ms(interval_ms);
        }
    }
}
