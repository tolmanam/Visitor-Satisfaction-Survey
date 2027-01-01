#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "pico/time.h"
#include "ff.h"
#include "diskio.h"
#include "tusb.h"
#include "gps.h"
#include "audio.h"

#define MSC_IO_TIMEOUT_MS 5000u

static volatile bool s_msc_ready = false;
static volatile bool s_io_done = false;
static volatile bool s_io_ok = false;
static volatile uintptr_t s_io_tag = 0u;
static bool s_sync_supported = true;
static uint8_t s_dev_addr = 0;

void usb_msc_set_ready(uint8_t dev_addr, bool ready) {
    s_dev_addr = dev_addr;
    s_msc_ready = ready;
    if (ready) {
        s_sync_supported = true;
    }
}

bool usb_msc_is_ready(void) {
    return s_msc_ready;
}

static bool msc_io_cb(uint8_t dev_addr, tuh_msc_complete_data_t const *cb_data) {
    (void)dev_addr;
    // Ignore stale callbacks from an earlier transfer that already timed out
    if (cb_data == NULL || cb_data->user_arg != s_io_tag) {
        return true;
    }
    s_io_ok = (cb_data->csw != NULL && cb_data->csw->status == 0);
    s_io_done = true;
    return true;
}

static uintptr_t begin_io_wait(void) {
    s_io_tag++;
    if (s_io_tag == 0u) {
        s_io_tag = 1u;
    }
    s_io_done = false;
    s_io_ok = false;
    return s_io_tag;
}

static bool wait_io_done(void) {
    absolute_time_t deadline = make_timeout_time_ms(MSC_IO_TIMEOUT_MS);
    while (!s_io_done && s_msc_ready && !time_reached(deadline)) {
        tuh_task();
        gps_task();
        audio_task();
    }
    return s_io_done;
}

static DRESULT msc_sync_cache(void) {
    if (!s_sync_supported) return RES_OK;

    msc_cbw_t cbw;
    memset(&cbw, 0, sizeof(cbw));
    cbw.signature = MSC_CBW_SIGNATURE;
    cbw.lun = 0u;
    cbw.cmd_len = 10u;
    cbw.command[0] = 0x35u; // SCSI SYNCHRONIZE CACHE (10), LBA=0, blocks=0 (flush all)

    uintptr_t tag = begin_io_wait();
    if (!tuh_msc_scsi_command(s_dev_addr, &cbw, NULL, msc_io_cb, tag)) {
        return RES_OK;
    }
    if (!wait_io_done()) {
        return RES_ERROR;
    }
    if (!s_io_ok) {
        // Drive cleanly rejected 0x35 (not supported); stop retrying until remount
        s_sync_supported = false;
    }
    return RES_OK;
}

DSTATUS disk_initialize(BYTE pdrv) {
    if (pdrv != 0) return STA_NOINIT;
    return s_msc_ready ? 0 : STA_NOINIT;
}

DSTATUS disk_status(BYTE pdrv) {
    if (pdrv != 0) return STA_NOINIT;
    return s_msc_ready ? 0 : STA_NOINIT;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv != 0 || !s_msc_ready) return RES_NOTRDY;
    if (count == 0) return RES_OK;
    if (count > UINT16_MAX) return RES_PARERR;

    uintptr_t tag = begin_io_wait();
    if (!tuh_msc_read10(s_dev_addr, 0, buff, sector, (uint16_t)count, msc_io_cb, tag)) {
        return RES_PARERR;
    }
    return (wait_io_done() && s_io_ok) ? RES_OK : RES_ERROR;
}

#if FF_FS_READONLY == 0
DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv != 0 || !s_msc_ready) return RES_NOTRDY;
    if (count == 0) return RES_OK;
    if (count > UINT16_MAX) return RES_PARERR;

    uintptr_t tag = begin_io_wait();
    if (!tuh_msc_write10(s_dev_addr, 0, buff, sector, (uint16_t)count, msc_io_cb, tag)) {
        return RES_PARERR;
    }
    return (wait_io_done() && s_io_ok) ? RES_OK : RES_ERROR;
}
#endif

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv != 0 || !s_msc_ready) return RES_NOTRDY;

    switch (cmd) {
        case CTRL_SYNC:
            return msc_sync_cache();
        case GET_SECTOR_COUNT:
            *(LBA_t *)buff = tuh_msc_get_block_count(s_dev_addr, 0);
            return RES_OK;
        case GET_SECTOR_SIZE:
            *(WORD *)buff = (WORD)tuh_msc_get_block_size(s_dev_addr, 0);
            return RES_OK;
        case GET_BLOCK_SIZE:
            *(DWORD *)buff = 1;
            return RES_OK;
        default:
            return RES_PARERR;
    }
}

DWORD get_fattime(void) {
    const gps_data_t *gps = gps_get_data();
    if (gps->has_date && gps->has_time) {
        int year = atoi(gps->utc_date);
        int mon = atoi(gps->utc_date + 5);
        int day = atoi(gps->utc_date + 8);
        int hour = atoi(gps->utc_time);
        int min = atoi(gps->utc_time + 3);
        int sec = atoi(gps->utc_time + 6);
        if (year >= 1980 && year <= 2107 && mon >= 1 && mon <= 12 && day >= 1 && day <= 31 &&
            hour >= 0 && hour <= 23 && min >= 0 && min <= 59 && sec >= 0 && sec <= 59) {
            return ((DWORD)(year - 1980) << 25) |
                   ((DWORD)mon << 21) |
                   ((DWORD)day << 16) |
                   ((DWORD)hour << 11) |
                   ((DWORD)min << 5) |
                   ((DWORD)(sec / 2));
        }
    }
    return ((DWORD)(2026 - 1980) << 25) | ((DWORD)12 << 21) | ((DWORD)30 << 16);
}
