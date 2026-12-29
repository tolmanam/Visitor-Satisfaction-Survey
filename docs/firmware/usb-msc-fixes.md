---
icon: lucide/bug
---

# RP2350 PIO-USB Host Linker & Runtime Fixes

This page documents the root causes behind the initial TinyUSB USB-A host linker mismatch on `rp2350-arm-s` and how they were resolved in [`source/usb_msc_test`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/source/usb_msc_test) on Dec 24, 2026.

## Summary of Issues Resolved

| # | Symptom / Trap | Root Cause | Fix Applied |
| :---: | :--- | :--- | :--- |
| 1 | Undefined `hcd_*` symbols when linking `tinyusb_host` with `CFG_TUH_RPI_PIO_USB=1` | `hcd_rp2040.c` guards itself with `!CFG_TUH_RPI_PIO_USB`, while `hcd_pio_usb.c` requires `CFG_TUH_RPI_PIO_USB`. `build/build.ninja` was stale and predated adding `hcd_pio_usb.c` to `CMakeLists.txt`. | Regenerated Ninja graph via `cmake --build` with `hcd_pio_usb.c` in `add_executable()` and added `PIO_USB_USE_TINYUSB`. |
| 2 | `stdio_usb` CDC warning / conflict in host mode | `pico_enable_stdio_usb(usb_msc_test 1)` expects `tinyusb_device` on rhport `0`, which isn't linked in host-only mode. | Set `pico_enable_stdio_usb(usb_msc_test 0)` and kept `pico_enable_stdio_uart(usb_msc_test 0)` (protects GPS `UART0` on `GP0`/`GP1`). |
| 3 | Silent out-of-bounds memory corruption in `hcd_pio_usb.c` | TinyUSB `0.18.0` hardcodes `#define RHPORT_OFFSET 1` in `hcd_pio_usb.c`. Calling `tuh_init(0)` computed `RHPORT_PIO(0) = (uint8_t)(0 - 1) = 255`. | Switched `tusb_config.h` to `CFG_TUSB_RHPORT1_MODE (OPT_MODE_HOST | OPT_MODE_FULL_SPEED)` and `main.c` to `BOARD_TUH_RHPORT 1`. |
| 4 | Invalid fallback MCU macro in `tusb_config.h` | `OPT_MCU_RP2350` does not exist in TinyUSB `0.18.0` (only worked because the SDK passed `-DCFG_TUSB_MCU=OPT_MCU_RP2040` on the command line). | Updated fallback to `OPT_MCU_RP2040` to match TinyUSB `0.18.0` and the Pico SDK. |
| 5 | USB enumeration timing mismatch on RP2350 | RP2350 defaults to `150 MHz`, which is **not** a multiple of `12 MHz` needed for PIO-USB's `48 MHz` (TX) / `96 MHz` (RX) dividers (`150/48 = 3.125`, `150/96 = 1.5625`). | Added `set_sys_clock_khz(120000, true);` in `main()` **before** `ws2812_init()` and `tuh_init()`. |
| 6 | Potential hang on mid-transfer drive pull | `diskio.c` spun `while (!s_io_done) { tuh_task(); }` without checking disconnect or timeout. | Added `MSC_IO_TIMEOUT_MS` (`5000 ms`) deadline, `s_msc_ready` loop guard, and `count == 0` early return. |

## Verification Evidence

After rebuilding all `83/83` targets cleanly:

- `hcd_rp2040.c.o` emits **`0`** symbols (compiled out cleanly).
- `hcd_pio_usb.c.o` exports all 15 `hcd_*` functions plus `pio_usb_host_irq_handler`.
- Final ELF symbol check:

```text
10001918 T f_mount
10001978 T f_open
10001d54 T f_sync
10001b6c T f_write
10002058 T hcd_configure
1000207c T hcd_init
100059dc T pio_usb_host_init
20000184 T pio_usb_host_irq_handler
10007dd8 T tuh_msc_read10
10007ee0 T tuh_msc_write10
```

- Notice `pio_usb_host_irq_handler` lives in SRAM (`0x20000184`, `__no_inline_not_in_flash_func`), avoiding XIP flash latency inside the PIO-USB frame handler.

## If You Later Want USB-C CDC Debug Logs

Host-only mode is intentionally simplest and matches standalone enclosure operation. If you ever need live `printf()` over the native USB-C port while running PIO-USB host on the USB-A port:

1. Link `tinyusb_device` alongside `tinyusb_host`.
2. Set `CFG_TUSB_RHPORT0_MODE = OPT_MODE_DEVICE`, `CFG_TUD_ENABLED = 1`, and `CFG_TUD_CDC = 1` (keeping `CFG_TUSB_RHPORT1_MODE = (OPT_MODE_HOST | OPT_MODE_FULL_SPEED)`).
3. Run `tud_init(0)` + `tud_task()` alongside `tuh_init(1)` + `tuh_task()` (typically splitting host onto core `1` as shown in `third_party/Pico-PIO-USB/examples/host_hid_to_device_cdc/`).
