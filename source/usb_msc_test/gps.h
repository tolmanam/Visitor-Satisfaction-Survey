#ifndef GPS_H_
#define GPS_H_

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool has_date;
    bool has_time;
    bool has_pos;
    char fix_status;       // 'A' = active/valid, 'V' = void/no fix
    uint8_t fix_quality;   // GGA fix quality (0 = invalid, 1 = GPS, 2 = DGPS, ...)
    uint8_t sats;          // Satellites in use from GGA
    uint32_t sentences;    // Total valid-checksum NMEA sentences received
    uint32_t last_rx_ms;   // Uptime ms of last valid sentence
    char utc_date[11];     // "YYYY-MM-DD" or ""
    char utc_time[9];      // "HH:MM:SS" or ""
    double latitude;       // Decimal degrees (+N / -S)
    double longitude;      // Decimal degrees (+E / -W)
} gps_data_t;

void gps_init(void);
void gps_task(void);
const gps_data_t *gps_get_data(void);

#endif
