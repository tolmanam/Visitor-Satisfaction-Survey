#ifndef UPS_H_
#define UPS_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *step;    // "ok", "cfg_w", "cal_w", "cal_r_w", "cal_r_r", "cal_mm", "bus_r_w", "bus_r_r", "cur_r_w", "cur_r_r"
    int ret;             // Last I2C SDK return code (e.g. -2 generic/NACK, -1 timeout, >=0 bytes)
    uint16_t detail;     // Context hex value (expected/actual cal or raw bus register)
    uint8_t sda_idle;    // SDA pad level sampled with internal pull-up before I2C mux
    uint8_t scl_idle;    // SCL pad level sampled with internal pull-up before I2C mux
    uint8_t sda_post;    // SDA pad level sampled after last operation
    uint8_t scl_post;    // SCL pad level sampled after last operation
    uint8_t scan_count;  // Number of ACKed 7-bit addresses (0x08..0x77)
    bool scan_timeout;   // True if bus scan aborted early on I2C timeout
    char scan_addrs[32]; // Pipe-separated hex addresses found (e.g. "0x40" or "0x40|0x43")
} ups_diag_t;

typedef struct {
    bool ok;             // True when the last INA219 read succeeded
    bool overflow;       // INA219 Bus Voltage register OVF bit (bit 0)
    uint16_t bus_mv;     // Battery/bus voltage at IN- in mV (4 mV/LSB)
    int32_t current_ma;  // Signed current in mA (1 mA/LSB, 0.01 ohm shunt)
    int32_t power_mw;    // Signed power in mW (bus_mv * current_ma / 1000)
    uint8_t pct;         // Estimated Li-Po SoC 0..100% (3.00-4.20 V linear)
    uint32_t last_rx_ms; // Uptime ms of last successful read
    uint32_t err_count;  // Consecutive I2C config/read failures
    ups_diag_t diag;     // Diagnostics from init and latest poll
} ups_data_t;

void ups_init(void);
void ups_read(void);
const ups_data_t *ups_get_data(void);

#endif
