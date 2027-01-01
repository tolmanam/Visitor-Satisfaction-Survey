#include "gps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "pico/time.h"

#define GPS_UART      uart0
#define GPS_TX_PIN    0u
#define GPS_RX_PIN    1u
#define GPS_BAUD      9600u
#define GPS_LINE_MAX  128u
#define GPS_MAX_FIELDS 20u

static gps_data_t s_gps;
static char s_line[GPS_LINE_MAX];
static size_t s_line_len = 0u;

static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    return -1;
}

static bool verify_checksum(const char *line) {
    if (line[0] != '$') return false;
    uint8_t cs = 0u;
    const char *p = line + 1;
    while (*p != '\0' && *p != '*') {
        cs ^= (uint8_t)(*p);
        p++;
    }
    if (*p != '*' || p[1] == '\0' || p[2] == '\0') return false;
    int hi = hex_val(p[1]);
    int lo = hex_val(p[2]);
    if (hi < 0 || lo < 0) return false;
    return cs == (uint8_t)((hi << 4) | lo);
}

static size_t split_fields(char *buf, char *fields[], size_t max_fields) {
    size_t count = 0u;
    if (max_fields == 0u) return 0u;
    fields[count++] = buf;
    for (char *p = buf; *p != '\0'; p++) {
        if (*p == '*') {
            *p = '\0';
            break;
        }
        if (*p == ',') {
            *p = '\0';
            if (count < max_fields) {
                fields[count++] = p + 1;
            }
        }
    }
    return count;
}

static bool parse_nmea_time(const char *s, char out[9]) {
    if (strlen(s) < 6u) return false;
    for (int i = 0; i < 6; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    char tmp[9];
    tmp[0] = s[0];
    tmp[1] = s[1];
    tmp[2] = ':';
    tmp[3] = s[2];
    tmp[4] = s[3];
    tmp[5] = ':';
    tmp[6] = s[4];
    tmp[7] = s[5];
    tmp[8] = '\0';
    memcpy(out, tmp, sizeof(tmp));
    return true;
}

static bool parse_nmea_date(const char *s, char out[11]) {
    if (strlen(s) != 6u) return false;
    for (int i = 0; i < 6; i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    // DDMMYY -> YYYY-MM-DD (century 20xx)
    char tmp[11];
    tmp[0] = '2';
    tmp[1] = '0';
    tmp[2] = s[4];
    tmp[3] = s[5];
    tmp[4] = '-';
    tmp[5] = s[2];
    tmp[6] = s[3];
    tmp[7] = '-';
    tmp[8] = s[0];
    tmp[9] = s[1];
    tmp[10] = '\0';
    memcpy(out, tmp, sizeof(tmp));
    return true;
}

static bool parse_nmea_coord(const char *val, const char *hemi, double *out_deg) {
    if (val[0] == '\0' || hemi[0] == '\0') return false;
    const char *dot = strchr(val, '.');
    if (dot == NULL || (size_t)(dot - val) < 3u) return false;

    size_t deg_len = (size_t)(dot - val) - 2u;
    if (deg_len > 3u) return false;

    char deg_buf[4];
    memcpy(deg_buf, val, deg_len);
    deg_buf[deg_len] = '\0';

    char *end = NULL;
    long deg = strtol(deg_buf, &end, 10);
    if (end == deg_buf || *end != '\0') return false;

    double minutes = strtod(val + deg_len, &end);
    if (end == val + deg_len) return false;

    double dec = (double)deg + (minutes / 60.0);
    char h = hemi[0];
    if (h == 'S' || h == 'W') {
        dec = -dec;
    } else if (h != 'N' && h != 'E') {
        return false;
    }

    *out_deg = dec;
    return true;
}

static void parse_rmc(char *fields[], size_t nfields) {
    if (nfields < 10u) return;

    if (parse_nmea_time(fields[1], s_gps.utc_time)) {
        s_gps.has_time = true;
    }
    if (parse_nmea_date(fields[9], s_gps.utc_date)) {
        s_gps.has_date = true;
    }

    char status = fields[2][0];
    s_gps.fix_status = (status == 'A') ? 'A' : 'V';

    if (s_gps.fix_status == 'A') {
        double lat = 0.0;
        double lon = 0.0;
        if (parse_nmea_coord(fields[3], fields[4], &lat) &&
            parse_nmea_coord(fields[5], fields[6], &lon)) {
            s_gps.latitude = lat;
            s_gps.longitude = lon;
            s_gps.has_pos = true;
        }
    } else {
        s_gps.has_pos = false;
    }
}

static void parse_gga(char *fields[], size_t nfields) {
    if (nfields < 8u) return;

    if (parse_nmea_time(fields[1], s_gps.utc_time)) {
        s_gps.has_time = true;
    }

    long quality = strtol(fields[6], NULL, 10);
    if (quality >= 0 && quality <= 255) {
        s_gps.fix_quality = (uint8_t)quality;
    }

    long sats = strtol(fields[7], NULL, 10);
    if (sats >= 0 && sats <= 255) {
        s_gps.sats = (uint8_t)sats;
    }

    if (s_gps.fix_quality > 0u) {
        double lat = 0.0;
        double lon = 0.0;
        if (parse_nmea_coord(fields[2], fields[3], &lat) &&
            parse_nmea_coord(fields[4], fields[5], &lon)) {
            s_gps.latitude = lat;
            s_gps.longitude = lon;
            s_gps.has_pos = true;
        }
    } else {
        s_gps.has_pos = false;
    }
}

static void process_line(char *line) {
    if (!verify_checksum(line)) return;

    s_gps.sentences++;
    s_gps.last_rx_ms = to_ms_since_boot(get_absolute_time());

    char *fields[GPS_MAX_FIELDS];
    size_t nfields = split_fields(line, fields, GPS_MAX_FIELDS);
    if (nfields == 0u || strlen(fields[0]) < 6u) return;

    // Match talker-agnostic sentence type ($GPRMC / $GNRMC, $GPGGA / $GNGGA, etc.)
    const char *type = fields[0] + 3;
    if (strcmp(type, "RMC") == 0) {
        parse_rmc(fields, nfields);
    } else if (strcmp(type, "GGA") == 0) {
        parse_gga(fields, nfields);
    }
}

void gps_init(void) {
    memset(&s_gps, 0, sizeof(s_gps));
    s_gps.fix_status = 'V';
    s_line_len = 0u;

    uart_init(GPS_UART, GPS_BAUD);
    gpio_set_function(GPS_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(GPS_RX_PIN, GPIO_FUNC_UART);
    uart_set_format(GPS_UART, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(GPS_UART, true);
}

void gps_task(void) {
    while (uart_is_readable(GPS_UART)) {
        char c = (char)uart_getc(GPS_UART);
        if (c == '$') {
            s_line[0] = '$';
            s_line_len = 1u;
        } else if (c == '\r' || c == '\n') {
            if (s_line_len > 0u) {
                s_line[s_line_len] = '\0';
                process_line(s_line);
                s_line_len = 0u;
            }
        } else if (s_line_len > 0u) {
            if (s_line_len < GPS_LINE_MAX - 1u) {
                s_line[s_line_len++] = c;
            } else {
                // Line too long; discard until next '$'
                s_line_len = 0u;
            }
        }
    }
}

const gps_data_t *gps_get_data(void) {
    return &s_gps;
}
