#include "ups.h"

#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "pico/time.h"

#define UPS_I2C              i2c1
#define UPS_SDA_PIN          2u      // Carrier PCB v1.9: cross-routed to U2.9 (HAT GP6)
#define UPS_SCL_PIN          3u      // Carrier PCB v1.9: cross-routed to U2.10 (HAT GP7)
#define UPS_I2C_ADDR         0x40u   // Pico-UPS-B INA219 (A0=A1=GND)
#define UPS_I2C_BAUD         100000u
#define UPS_I2C_TIMEOUT_US   5000u
#define UPS_SCAN_TIMEOUT_US  2000u

#define INA219_REG_CONFIG    0x00u
#define INA219_REG_BUS_V     0x02u
#define INA219_REG_CURRENT   0x04u
#define INA219_REG_CALIB     0x05u

// Pico-UPS-B schematic R1 = 0.01 ohm 1% 2512 shunt.
// Current_LSB = 1 mA -> Cal = trunc(0.04096 / (0.001 * 0.01)) = 4096 (0x1000).
// Polarity follows INA219 convention (positive = IN+ -> IN-); verify on hardware.
#define INA219_CAL_VALUE     4096u

// BRNG=1 (32 V, 4 mV/LSB), PG=01 (/2, +-80 mV = +-8 A across 0.01 ohm),
// BADC=1011 (12-bit, 8 avg), SADC=1011 (12-bit, 8 avg), MODE=111 (continuous).
#define INA219_CONFIG_VALUE  0x2DDFu

#define LIPO_EMPTY_MV        3000
#define LIPO_FULL_MV         4200

static ups_data_t s_ups;
static bool s_configured = false;

static void record_diag(const char *step, int ret, uint16_t detail) {
    s_ups.diag.step = step;
    s_ups.diag.ret = ret;
    s_ups.diag.detail = detail;
    s_ups.diag.sda_post = gpio_get(UPS_SDA_PIN) ? 1u : 0u;
    s_ups.diag.scl_post = gpio_get(UPS_SCL_PIN) ? 1u : 0u;
}

static void ups_scan_bus(void) {
    s_ups.diag.scan_count = 0u;
    s_ups.diag.scan_timeout = false;
    s_ups.diag.scan_addrs[0] = '\0';
    size_t pos = 0u;

    for (uint8_t addr = 0x08u; addr <= 0x77u; addr++) {
        uint8_t rx = 0u;
        int ret = i2c_read_timeout_us(UPS_I2C, addr, &rx, 1u, false, UPS_SCAN_TIMEOUT_US);
        if (ret == PICO_ERROR_TIMEOUT) {
            s_ups.diag.scan_timeout = true;
            break;
        }
        if (ret >= 0) {
            s_ups.diag.scan_count++;
            if (pos < sizeof(s_ups.diag.scan_addrs) - 1u) {
                int n = snprintf(s_ups.diag.scan_addrs + pos,
                                 sizeof(s_ups.diag.scan_addrs) - pos,
                                 "%s0x%02X",
                                 (pos > 0u) ? "|" : "",
                                 (unsigned)addr);
                if (n > 0 && pos + (size_t)n < sizeof(s_ups.diag.scan_addrs)) {
                    pos += (size_t)n;
                } else {
                    pos = sizeof(s_ups.diag.scan_addrs) - 1u;
                }
            }
        }
    }
}

static bool ina219_write_u16(uint8_t reg, uint16_t val, const char *step) {
    uint8_t buf[3] = {
        reg,
        (uint8_t)(val >> 8),
        (uint8_t)(val & 0xFFu),
    };
    int ret = i2c_write_timeout_us(UPS_I2C, UPS_I2C_ADDR, buf, sizeof(buf), false, UPS_I2C_TIMEOUT_US);
    if (ret != (int)sizeof(buf)) {
        record_diag(step, ret, val);
        return false;
    }
    return true;
}

static bool ina219_read_u16(uint8_t reg, uint16_t *out, const char *w_step, const char *r_step) {
    int ret = i2c_write_timeout_us(UPS_I2C, UPS_I2C_ADDR, &reg, 1u, true, UPS_I2C_TIMEOUT_US);
    if (ret != 1) {
        record_diag(w_step, ret, reg);
        return false;
    }
    uint8_t buf[2];
    ret = i2c_read_timeout_us(UPS_I2C, UPS_I2C_ADDR, buf, sizeof(buf), false, UPS_I2C_TIMEOUT_US);
    if (ret != (int)sizeof(buf)) {
        record_diag(r_step, ret, reg);
        return false;
    }
    *out = (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    return true;
}

static bool ina219_configure(void) {
    if (!ina219_write_u16(INA219_REG_CONFIG, INA219_CONFIG_VALUE, "cfg_w")) {
        return false;
    }
    if (!ina219_write_u16(INA219_REG_CALIB, INA219_CAL_VALUE, "cal_w")) {
        return false;
    }
    uint16_t cal_check = 0u;
    if (!ina219_read_u16(INA219_REG_CALIB, &cal_check, "cal_r_w", "cal_r_r")) {
        return false;
    }
    if (cal_check != INA219_CAL_VALUE) {
        record_diag("cal_mm", 0, cal_check);
        return false;
    }
    return true;
}

static uint8_t estimate_lipo_pct(uint16_t bus_mv) {
    int32_t mv = (int32_t)bus_mv;
    if (mv <= LIPO_EMPTY_MV) return 0u;
    if (mv >= LIPO_FULL_MV) return 100u;
    return (uint8_t)(((mv - LIPO_EMPTY_MV) * 100) / (LIPO_FULL_MV - LIPO_EMPTY_MV));
}

void ups_init(void) {
    memset(&s_ups, 0, sizeof(s_ups));
    s_ups.diag.step = "init";
    s_configured = false;

    // Sample idle pad levels with pull-ups before switching to I2C1 peripheral control
    gpio_init(UPS_SDA_PIN);
    gpio_set_dir(UPS_SDA_PIN, GPIO_IN);
    gpio_pull_up(UPS_SDA_PIN);
    gpio_init(UPS_SCL_PIN);
    gpio_set_dir(UPS_SCL_PIN, GPIO_IN);
    gpio_pull_up(UPS_SCL_PIN);
    sleep_us(200);
    s_ups.diag.sda_idle = gpio_get(UPS_SDA_PIN) ? 1u : 0u;
    s_ups.diag.scl_idle = gpio_get(UPS_SCL_PIN) ? 1u : 0u;

    i2c_init(UPS_I2C, UPS_I2C_BAUD);
    gpio_set_function(UPS_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(UPS_SCL_PIN, GPIO_FUNC_I2C);
    // Pico-UPS-B schematic shows no external I2C pull-ups on U2.9/U2.10; enable internal pull-ups.
    gpio_pull_up(UPS_SDA_PIN);
    gpio_pull_up(UPS_SCL_PIN);

    s_configured = ina219_configure();
    if (!s_configured) {
        ups_scan_bus();
    } else {
        record_diag("cfg_ok", 0, INA219_CAL_VALUE);
    }
}

void ups_read(void) {
    if (!s_configured) {
        s_configured = ina219_configure();
        if (!s_configured) {
            s_ups.ok = false;
            s_ups.err_count++;
            ups_scan_bus();
            return;
        }
    }

    uint16_t raw_bus = 0u;
    uint16_t raw_current = 0u;
    if (!ina219_read_u16(INA219_REG_BUS_V, &raw_bus, "bus_r_w", "bus_r_r") ||
        !ina219_read_u16(INA219_REG_CURRENT, &raw_current, "cur_r_w", "cur_r_r")) {
        s_ups.ok = false;
        s_ups.err_count++;
        s_configured = false; // Re-initialize on next poll (e.g. after brown-out or hot-plug)
        ups_scan_bus();
        return;
    }

    uint16_t bus_mv = (uint16_t)((raw_bus >> 3) * 4u);
    int32_t current_ma = (int32_t)(int16_t)raw_current;
    int32_t power_mw = ((int32_t)bus_mv * current_ma) / 1000;

    s_ups.ok = true;
    s_ups.overflow = (raw_bus & 0x0001u) != 0u;
    s_ups.bus_mv = bus_mv;
    s_ups.current_ma = current_ma;
    s_ups.power_mw = power_mw;
    s_ups.pct = estimate_lipo_pct(bus_mv);
    s_ups.last_rx_ms = to_ms_since_boot(get_absolute_time());
    s_ups.err_count = 0u;
    record_diag("ok", 0, raw_bus);
}

const ups_data_t *ups_get_data(void) {
    return &s_ups;
}
