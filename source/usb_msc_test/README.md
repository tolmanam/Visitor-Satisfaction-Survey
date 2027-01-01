# USB MSC + GPS + UPS + LED + Audio Integration Test (`usb_msc_test`)

Standalone **Raspberry Pi Pico SDK** test firmware for the **Waveshare RP2350-USB-A**. It combines:

- **USB-A MSC + FatFS logger:** **TinyUSB `0.18.0`** host mode over **Pico-PIO-USB** (`GP12` D+ / `GP13` D- on `PIO0`, `120 MHz` `clk_sys`), appending a CSV row to `TESTLOG.CSV` every **`3 s`** (with header row created automatically when empty).
- **GPS NMEA parser (`gps.c` / `gps.h`):** Non-blocking `UART0` (`GP0` TX / `GP1` RX, `9600` baud) parsing talker-agnostic `$G*RMC` and `$G*GGA` sentences with XOR checksum verification (UTC date/time, lat/lon, fix status, quality, satellites, sentence count).
- **UPS telemetry (`ups.c` / `ups.h`):** `I2C1` (`GP2` `SDA` / `GP3` `SCL`, `100 kHz`, internal pull-ups enabled, `5 ms` timeout) reading the **Pico-UPS-B `INA219`** (`0x40`, `0.01 Ω` shunt `R1`, `Cal = 4096` → `1 mA/LSB`) before each log write for battery voltage (`ups_v`), signed current (`ups_ma`), signed power (`ups_mw`), and linear `3.00–4.20 V` SoC estimate (`ups_pct`). Missing/unresponsive INA219 logs `ups_ok=0` with blank telemetry columns without failing the MSC test.
- **External LED (`GP28`):** Active-HIGH output (`LED5_GP28` on carrier PCB `v1.9`), alternating opposite the onboard **`GP16` WS2812** heartbeat.
- **Passive piezo buzzer (`GP29`, `audio.c` / `audio.h`):** Non-blocking PWM sequencer (`1 MHz` tick from `120 MHz` `clk_sys`) playing one of 8 named `SoundPreset` clips (`chime`, `robin`, `cricket`, `fanfare`, `arpeggio`, `dewdrop`, `pulse`, `upward`) without immediate repeats every **`3 s`**.

CSV row format written to `TESTLOG.CSV`:

```text
seq,audio,utc_date,utc_time,latitude,longitude,fix_status,fix_quality,sats,sentences,uptime_ms,ups_ok,ups_v,ups_ma,ups_mw,ups_pct,err_count,last_err
```

A companion timestamped diagnostic file (`UPSDIAG.CSV`, valid 8.3 filename) is also appended on every `3 s` write within the same `f_mount` session to help debug `Pico-UPS-B` `INA219` `I2C1` bring-up:

```text
seq,utc_date,utc_time,uptime_ms,ups_ok,step,ret,detail,err_count,sda_idle,scl_idle,sda_post,scl_post,scan_count,scan_addrs,scan_timeout,bus_mv,current_ma,overflow
```

Both `stdio_usb` and `stdio_uart` are disabled so host-only TinyUSB runs cleanly without conflicting with GPS `UART0` (`GP0`/`GP1`).

## Prerequisites

1. **Initialize submodules** (if cloning fresh) so `third_party/Pico-PIO-USB` and `third_party/fatfs` are populated:

   ```bash
   git submodule update --init --recursive
   ```

2. **Toolchain** (verified versions on the ChromeOS Crostini dev host):
   - CMake `3.25.1`
   - Ninja `1.11.1`
   - `arm-none-eabi-gcc` `12.2.1`
   - Raspberry Pi Pico SDK (TinyUSB `0.18.0`) with `PICO_SDK_PATH` exported (current workspace: `/home/amtolma/opt/pico/pico-sdk`)

## Building the Binary

All commands below assume your working directory is `source/usb_msc_test/` (adjust paths if running from the repo root).

### Incremental Build

If `build/` is already configured for this directory:

```bash
cmake --build build
```

### Clean Configure & Build

Required on a fresh clone, after moving the directory, or if `PICO_SDK_PATH` / toolchain versions change:

```bash
rm -rf build
cmake -S . -B build -G Ninja \
      -DPICO_BOARD=pico2 \
      -DPICO_PLATFORM=rp2350-arm-s \
      -DPICO_SDK_PATH="${PICO_SDK_PATH:-/home/amtolma/opt/pico/pico-sdk}"
cmake --build build
```

*(If `PICO_SDK_PATH` is already set in your environment, you can omit `-DPICO_SDK_PATH=...` — `pico_sdk_import.cmake` reads it automatically.)*

### Verify Build Output

Build artifacts are generated in `build/` (most notably `build/usb_msc_test.uf2` and `build/usb_msc_test.elf`):

```bash
arm-none-eabi-size build/usb_msc_test.elf
ls -lh build/usb_msc_test.uf2
```

Last verified build (Dec 31, 2026):

```text
   text    data     bss     dec     hex filename
  82828       0   13080   95908   176a4 build/usb_msc_test.elf
-rw-r--r-- 1 amtolma amtolma 155K build/usb_msc_test.uf2
```

Optional check that TinyUSB linked the PIO-USB host controller (and **not** the native RP2040/RP2350 HCD):

```bash
# Should print 0 (hcd_rp2040.c compiled out cleanly)
arm-none-eabi-nm build/CMakeFiles/usb_msc_test.dir/home/amtolma/opt/pico/pico-sdk/lib/tinyusb/src/portable/raspberrypi/rp2040/hcd_rp2040.c.o | wc -l

# Should print strong 'T' symbols for hcd_configure, hcd_init, and pio_usb_host_irq_handler
arm-none-eabi-nm build/usb_msc_test.elf | grep -E " (hcd_init|hcd_configure|pio_usb_host_irq_handler)$"
```

## Flashing the Device

> **Power safety:** The Waveshare RP2350-USB-A ties USB-C `VBUS`, header `5V` (`VSYS`), and USB-A `VBUS` directly together with no backfeed diode. Disconnect external carrier power (`VSYS_MCU`) before connecting the USB-C port to your computer.

> **ChromeOS Crostini note:** Direct `mount /dev/sda1` fails with `permission denied`, and the CMake-built `picotool` v2.3.1 lacks USB support (`PICOTOOL_NO_LIBUSB`). Use **UF2 drag-and-drop via ChromeOS Files** instead.

1. Hold the **BOOTSEL** button on the Waveshare RP2350-USB-A while plugging its USB-C port into your computer (or double-tap reset if configured).
2. Wait for the **`RP2350`** removable drive to appear in **ChromeOS Files** (or your OS file manager).
3. Copy or drag `build/usb_msc_test.uf2` onto the `RP2350` drive.
4. The board reboots automatically and starts running the firmware (`GP16` WS2812 begins blinking blue while waiting for a thumb drive).

## Checking Runtime Status (`GP16` WS2812 LED)

Plug a FAT32-formatted USB-A flash drive into the RP2350-USB-A port and watch the onboard RGB LED:

| Color / Pattern | State | Meaning |
| :--- | :--- | :--- |
| **Blue blink (`500 ms`)** | `APP_WAITING` | Running at `120 MHz`; waiting for a USB-A MSC drive on `GP12`/`GP13`. `GP28` alternates opposite `GP16`; audio still plays every `3 s`. |
| **Amber pulse** | Writing | Drive mounted; appending a CSV row to `TESTLOG.CSV` every `3 s` (`f_mount` → `f_open` → trailing-`\n` check → single `f_write` → `f_close` with SCSI `SYNCHRONIZE CACHE (10)`), then playing the selected audio clip. |
| **Green blink (`500 ms`)** | `APP_OK` | Latest `TESTLOG.CSV` row written, synced, closed, and unmounted. Continues every `3 s`. |
| **Red fast blink (`150 ms`)** | `APP_ERROR` | `tuh_init(1)` failed or FatFS returned an error (retries every `500 ms` while mounted; suppresses buzzer retries until write succeeds). |

## Related Documentation

- [Build & Flash Workflow](../../docs/firmware/build-and-flash.md)
- [Firmware Architecture](../../docs/firmware/architecture.md)
- [RP2350 PIO-USB Host Linker & Runtime Fixes](../../docs/firmware/usb-msc-fixes.md)
- [Hardware Pinout](../../docs/hardware/pinout.md)
