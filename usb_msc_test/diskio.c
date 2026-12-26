#include <string.h>
#include "pico/time.h"
#include "ff.h"
#include "diskio.h"
#include "tusb.h"

#define MSC_IO_TIMEOUT_MS 5000u

static volatile bool s_msc_ready = false;
static volatile bool s_io_done = false;
static volatile bool s_io_ok = false;
static uint8_t s_dev_addr = 0;

void usb_msc_set_ready(uint8_t dev_addr, bool ready) {
    s_dev_addr = dev_addr;
    s_msc_ready = ready;
}

bool usb_msc_is_ready(void) {
    return s_msc_ready;
}

static bool msc_io_cb(uint8_t dev_addr, tuh_msc_complete_data_t const *cb_data) {
    (void)dev_addr;
    s_io_ok = (cb_data != NULL && cb_data->csw != NULL && cb_data->csw->status == 0);
    s_io_done = true;
    return true;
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

    s_io_done = false;
    s_io_ok = false;
    if (!tuh_msc_read10(s_dev_addr, 0, buff, sector, (uint16_t)count, msc_io_cb, 0)) {
        return RES_PARERR;
    }
    absolute_time_t deadline = make_timeout_time_ms(MSC_IO_TIMEOUT_MS);
    while (!s_io_done && s_msc_ready && !time_reached(deadline)) {
        tuh_task();
    }
    return (s_io_done && s_io_ok) ? RES_OK : RES_ERROR;
}

#if FF_FS_READONLY == 0
DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
    if (pdrv != 0 || !s_msc_ready) return RES_NOTRDY;
    if (count == 0) return RES_OK;

    s_io_done = false;
    s_io_ok = false;
    if (!tuh_msc_write10(s_dev_addr, 0, buff, sector, (uint16_t)count, msc_io_cb, 0)) {
        return RES_PARERR;
    }
    absolute_time_t deadline = make_timeout_time_ms(MSC_IO_TIMEOUT_MS);
    while (!s_io_done && s_msc_ready && !time_reached(deadline)) {
        tuh_task();
    }
    return (s_io_done && s_io_ok) ? RES_OK : RES_ERROR;
}
#endif

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv != 0 || !s_msc_ready) return RES_NOTRDY;

    switch (cmd) {
        case CTRL_SYNC:
            return RES_OK;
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
    return ((DWORD)(2026 - 1980) << 25) | ((DWORD)12 << 21) | ((DWORD)24 << 16);
}
