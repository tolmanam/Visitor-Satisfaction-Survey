---
icon: lucide/layers
---

# Firmware Architecture

The active firmware workspace is [`source/usb_msc_test/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/source/usb_msc_test), built on the **Raspberry Pi Pico SDK** (`rp2350-arm-s`, `PICO_BOARD=pico2`) with vendored **Pico-PIO-USB** and **FatFS**. Hardware bring-up and burn-in tests live alongside it under [`source/burn-in-test/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/source/burn-in-test).

## Software Stack

```mermaid
flowchart TB
    APP["Application (main.c)\n120 MHz clock • WS2812 status • hello.txt writer"]
    FAT["FatFS (third_party/fatfs)\nff.c • ffsystem.c • ffunicode.c"]
    DISK["Block Glue (diskio.c)\n5000 ms timeout • disconnect guard"]
    MSC["TinyUSB 0.18.0 Host Stack\nusbh.c • hub.c • msc_host.c"]
    HCD["PIO-USB HCD (hcd_pio_usb.c)\nRHPORT_OFFSET = 1 (port 1)"]
    PIOUSB["Pico-PIO-USB (third_party/Pico-PIO-USB)\npio0 SM 0–2 • DMA Ch 0 • 1 ms SOF timer"]
    HW["Waveshare RP2350-USB-A\nGP12 (D+) / GP13 (D-) • GP16 WS2812 (pio1)"]

    APP --> FAT
    APP -->|"tuh_task() / tuh_init(1)"| MSC
    FAT --> DISK
    DISK -->|"tuh_msc_read10 / write10"| MSC
    MSC --> HCD
    HCD --> PIOUSB
    PIOUSB --> HW
    APP -->|"pio1 SM 0 (800 kHz)"| HW
```

## Runtime State Machine (`usb_msc_test`)

Because `pico_stdio_usb` and `pico_stdio_uart` are both disabled for standalone host-only operation, the onboard **WS2812 RGB LED (`GP16`)** reports state transitions:

```mermaid
stateDiagram-v2
    [*] --> Init: Power-on / Cold boot
    Init --> Waiting: set_sys_clock_khz(120000)\nws2812_init(pio1)\ntuh_init(1) == true
    Init --> Error: tuh_configure / tuh_init failed

    Waiting --> Mounting: tuh_msc_mount_cb()\n200 ms settle delay
    Mounting --> Writing: disk_initialize() OK
    Writing --> OK: f_write (bw == len)\nf_sync() + f_close() OK
    Writing --> Error: FatFS error\n(retry in 500 ms)
    Error --> Writing: Retry timer elapsed\n& MSC still ready

    OK --> Waiting: tuh_msc_umount_cb()
    Error --> Waiting: tuh_msc_umount_cb()
    Writing --> Waiting: Mid-transfer unplug\n(s_msc_ready = false)
```

### Onboard `GP16` WS2812 Status Codes

| Color / Pattern | State | Meaning |
| :--- | :--- | :--- |
| **Blue blink (`500 ms`)** | `APP_WAITING` | Running at `120 MHz`; waiting for a FAT32 USB-A drive to enumerate on `GP12`/`GP13`. |
| **Amber solid** | `writing` | MSC device mounted; performing `f_mount` → `f_open` → `f_lseek` → `f_write` → `f_sync` → `f_close`. |
| **Green blink (`500 ms`)** | `APP_OK` | `hello.txt` written, synced, closed, and unmounted cleanly. Safe to power off and inspect on desktop. |
| **Red fast blink (`150 ms`)** | `APP_ERROR` | `tuh_init(1)` failed or a FatFS call returned an error (retries every `500 ms` while drive remains mounted). |

## Key Configuration Settings

### TinyUSB (`source/usb_msc_test/tusb_config.h`)

- `CFG_TUSB_MCU = OPT_MCU_RP2040` (fallback matches SDK; `OPT_MCU_RP2350` does not exist in TinyUSB `0.18.0`)
- `CFG_TUSB_OS = OPT_OS_PICO`
- `CFG_TUSB_RHPORT1_MODE = (OPT_MODE_HOST | OPT_MODE_FULL_SPEED)` (PIO-USB is always port `1`)
- `CFG_TUH_ENABLED = 1`, `CFG_TUH_RPI_PIO_USB = 1`, `CFG_TUH_MAX_SPEED = OPT_MODE_FULL_SPEED`
- `CFG_TUH_HUB = 1`, `CFG_TUH_MSC = 1`, `CFG_TUH_DEVICE_MAX = 4`, `CFG_TUH_MSC_BUFSIZE = 512`

### FatFS (`source/usb_msc_test/third_party/fatfs/source/ffconf.h`)

| Macro | Current Value | Notes |
| :--- | :--- | :--- |
| `FF_FS_READONLY` | `0` | Read/write enabled. |
| `FF_USE_LFN` | `0` | 8.3 filenames only (`hello.txt` is valid; keep CSV logs 8.3 such as `SURVEY01.CSV` or enable LFN). |
| `FF_MIN_SS` / `FF_MAX_SS` | `512` / `512` | Standard 512-byte thumb-drive sectors. |
| `FF_CODE_PAGE` | `932` | Default Shift-JIS; safe for ASCII, **recommend changing to `437` (U.S.)** for production. |
| `FF_FS_NORTC` | `0` | Uses `get_fattime()` in `diskio.c` (currently hardcoded to `2026-12-24`; tie to GPS UTC later). |

### Block I/O Safety (`source/usb_msc_test/diskio.c`)

- Both `disk_read()` and `disk_write()` guard their `while` loops with `!s_io_done && s_msc_ready && !time_reached(deadline)` (`MSC_IO_TIMEOUT_MS = 5000`).
- Zero-length requests (`count == 0`) return `RES_OK` immediately.
- Disconnects clear `s_msc_ready` in `tuh_msc_umount_cb()`, preventing indefinite blocking on a surprise drive pull.

## Archived Arduino-Pico Smoke Test

Before migrating to the Pico SDK, an Arduino-Pico smoke test verified basic hardware I/O:

- Non-blocking `millis()` LED alternation (`GP16` vs. `GP27` — **button LEDs on carrier `v1.7.1` are `GP9`, `GP10`, `GP26–GP28`**).
- Non-repeating `SoundPreset` passive piezo sequencer (`GP26` on bench jumper — **must move to `GP29`** for carrier `v1.7.1`).
- `Serial1` NMEA `RMC`/`GGA` fix-status check at `9600` baud (`UART0` on `GP0`/`GP1` → `U3.1`/`U3.2`).

*(Note: `source/usb_msc_test/` only drives `GP12`/`GP13` PIO-USB and `GP16` WS2812, so it has no pinout conflict with carrier `v1.7.1`.)*
