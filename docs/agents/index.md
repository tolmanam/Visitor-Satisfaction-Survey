---
icon: lucide/bot
---

# AI Agent Guide & Operating Context

This page is written specifically for AI coding/hardware agents working in `/home/amtolma/sandbox/nature-center`. It separates **verified workspace state** from **planned work** and highlights non-obvious traps that cost hours if rediscovered from scratch.

!!! warning "Handoff vs. Current Workspace State"
    The original handoff summary described the USB-A Host linker mismatch as an active blocker. **That blocker is already resolved in the workspace.** The combined GPS + `GP28` LED + `GP29` audio + 3 s `TESTLOG.CSV` test **passed on hardware** (`seq 1–24`, exact `3000 ms` cadence, `err_count=0`, 15–16 sats). The Dec 31 rebuild (`155 KB`, zero warnings) fixes the onboard `GP16` WS2812 **RGB** byte order, hardens `diskio.c` / `main.c` writes, adds `Pico-UPS-B` `INA219` telemetry (`ups.c` / `ups.h`, `I2C1` `GP2`/`GP3`, `0x40`; returned `ups_ok=0` on initial bench run), and writes companion timestamped `I2C1` diagnostics to `UPSDIAG.CSV`.

## Project Rationale & Non-Goals

- **Problem:** Built in-house for a nature center manager to collect visitor feedback across three sites without the recurring fees of commercial products.
- **Intentionally offline (no Wi-Fi/BLE/ESP32):** Do **not** propose migrating to ESP32, adding Wi-Fi/Bluetooth, or relying on cloud services. Staff are not IT specialists, and managed county networks make connected devices hard to deploy and maintain long-term.
- **Minimum viable data:** A plain CSV file with votes and timestamps is all that is required — no dashboards, apps, or servers.
- **Zero-config site ID via GPS:** GPS sets accurate UTC time and provides rough location so identical units deployed across the three sites can be distinguished without user configuration.
- **Staff-friendly export:** Retrieving the CSV via a FAT32 USB thumb drive is an intentional UX choice for non-technical staff; do **not** replace it with network sync, SD-only internal access, or CLI extraction.

## Verified Environment & Constraints

| Fact | Value / Rule |
| :--- | :--- |
| **Workspace Root** | `/home/amtolma/sandbox/nature-center` |
| **Python Tooling** | `/home/amtolma/sandbox/nature-center/src` (`generate_kicad_project.py`) |
| **Microcontroller Source** | `/home/amtolma/sandbox/nature-center/source` (`usb_msc_test/`, `burn-in-test/`) |
| **Active Firmware Project** | `/home/amtolma/sandbox/nature-center/source/usb_msc_test` |
| **Docs Site** | Zensical (`zensical.toml`, `docs/`, `uv` venv at `.venv`) |
| **Dev Host** | ChromeOS Crostini Linux container |
| **Build Tools** | CMake `3.25.1`, Ninja `1.11.1`, `arm-none-eabi-gcc` `12.2.1` |
| **Pico SDK** | `PICO_SDK_PATH=/home/amtolma/opt/pico/pico-sdk` (TinyUSB `0.18.0`) |
| **Target Platform / Board** | `PICO_PLATFORM=rp2350-arm-s`, `PICO_BOARD=pico2` |
| **Vendored Libraries** | `source/usb_msc_test/third_party/Pico-PIO-USB`, `source/usb_msc_test/third_party/fatfs` |
| **Flashing Constraint** | Direct `/dev/sda1` mount fails in Crostini (`permission denied`). CMake-built `picotool` v2.3.1 has `PICOTOOL_NO_LIBUSB`. **Always flash via `.uf2` drag-and-drop in ChromeOS Files to the `RP2350` drive.** |
| **Sandbox Constraint** | Sandboxed shell commands may not have `/home/amtolma/opt/pico/pico-sdk` mounted. Re-run only the `cmake --build` invocation with elevated permissions if it reports `pico-sdk not found`. |

## Non-Negotiable Hardware & Firmware Invariants

Violating any of these will cause silent failure, hardware damage, or broken builds:

1. **TinyUSB `0.18.0` MCU Macro:** Never set `CFG_TUSB_MCU` to `OPT_MCU_RP2350` in `tusb_config.h` — that macro does not exist in TinyUSB `0.18.0`. Use `OPT_MCU_RP2040` (the Pico SDK already passes `-DCFG_TUSB_MCU=OPT_MCU_RP2040`).
2. **PIO-USB Root Hub Port is `1`, NOT `0`:** TinyUSB's `hcd_pio_usb.c` hardcodes `#define RHPORT_OFFSET 1`. Passing `0` to `tuh_configure()` / `tuh_init()` underflows `uint8_t` (`0 - 1 = 255`) and corrupts memory. Always use:
   - `#define CFG_TUSB_RHPORT1_MODE (OPT_MODE_HOST | OPT_MODE_FULL_SPEED)` in `tusb_config.h`
   - `#define BOARD_TUH_RHPORT 1` in `main.c`
3. **`clk_sys` Must Be a Multiple of 12 MHz:** RP2350 boots at `150 MHz`, which cannot cleanly divide to PIO-USB's `48 MHz`/`96 MHz` rates. Always call `set_sys_clock_khz(120000, true);` **before** `ws2812_init()` and `tuh_init()`.
4. **PIO Block Separation:** `pio0` (SM `0, 1, 2` + DMA ch `0`) is reserved for `Pico-PIO-USB` (`GP12`/`GP13`). Keep the onboard WS2812 RGB LED (`GP16`) on `pio1` (SM `0`).
5. **Host-Only Mode Disables `pico_stdio_usb`:** Keep `pico_enable_stdio_usb(usb_msc_test 0)` unless you explicitly implement dual-role USB (linking `tinyusb_device` on rhport `0` alongside `tinyusb_host` on rhport `1`). Keep `pico_enable_stdio_uart(usb_msc_test 0)` so debug `printf()` does not transmit garbage into GPS `UART0` (`GP0`/`GP1`).
6. **Hardware Layout & Power (Flat, Non-Stacked `v1.9`):** Waveshare RP2350-USB-A (`15.24 mm` row spacing) cannot directly stack with 40-pin Pico boards (`17.78 mm` row spacing). Carrier PCB `v1.9` places **`U1` (`RP2350-USB-A`), `U2` (`Pico-UPS-B`), and `U3` (`Pico-GPS-L76X`) flat side by side** on a compact **`100 × 85 mm`** board (fits `≤ 100 × 100 mm` prototype pricing tier) so nothing is cantilevered and the GPS patch antenna stays clear of the UPS/Li-Po battery. Route the USB-A flash drive via a short, strain-relieved interior **patch-panel jumper**. Power enters through **Adafruit PID 6153** (USB-C screw panel mount → **6-pin `JST-PH 2.00 mm`**, `J1`), which has **internal `5.1 kΩ` `Rd` pulldowns** molded into the panel-mount end (confirmed by `adafruit2` in forum topic `224718` — do **not** add external CC pulldowns; only `VBUS_IN` and `GND` connect). Keep `GND` continuous; the door interlock switch (`COM` → `NO`) switches `VSYS` (`VSYS_UPS` → `VSYS_MCU`), never `GND`.
   - **Direct `VSYS` tie (no backfeed diode):** Per `docs/assets/RP2350-USB-A-Schematic.pdf`, USB-C `VBUS`, header `5V` (`VSYS`), and USB-A `VBUS` are tied directly together — **treat RP2350 USB-C as a service-only lead when `VSYS_MCU` is off.**
   - **`Pico-UPS-B` `INA219` telemetry (`0x40`, `0.01 Ω` shunt `R1`):** Hard-wired on the HAT to **`U2.9` (`SDA`, silkscreened `GP6`)** and **`U2.10` (`SCL`, silkscreened `GP7`)**, and powered from **`+3V3` on `U2.36`**. The carrier PCB (`v1.9`) cross-routes **`U1` `GP2`/`GP3` (hardware `I2C1`) → `U2.9`/`U2.10`** so `GP4–GP8` remain contiguous for buttons, and routes **`U1` `GP0`/`GP1` (`UART0`) → `U3.1`/`U3.2`** (`Pico-GPS-L76X`). Earlier notes saying "leave `R13` untouched on `Pico-UPS-B`" were inaccurate: `Pico-UPS-B-Schematic.pdf` has no `R13` (`R13` is the 1.5 kΩ USB-A `D+` pull-up on `RP2350-USB-A`).
7. **Pin Reconciliation (`GP2–GP8`, `GP26–GP29`):** Target carrier PCB **`v1.9`** mapping is authoritative: `GP0`/`GP1` = `Pico-GPS-L76X` `UART0` (`U3.1`/`U3.2`); `GP2`/`GP3` = `Pico-UPS-B` `I2C1` (`SDA`/`SCL` → `U2.9`/`U2.10`, `+3V3` → `U2.36`); `GP4–GP8` = `BTN1–BTN5` (`J3.1–5`, `SW_COM_GND` on `J3.6`); `GP9, GP10, GP26–GP28` = `LED1–LED5` (`J3.7–11`, `LED_GND` on `J3.12`, internal 12 V resistors for 3.3 V direct drive); `GP29` = passive piezo buzzer (`J4.1`). Only `GP0–GP10` and `GP26–GP29` are exposed on `P1` (`GP11, GP14, GP15, GP17–GP25` are `NC`; `GP12/13/16` are onboard USB-A/WS2812). The old Arduino-Pico smoke test swapped `GP26` (buzzer) and `GP27` (external LED) — **do not copy smoke-test pin constants blindly.** (`source/usb_msc_test/` uses `GP0`/`GP1`/`GP2`/`GP3`/`GP12`/`GP13`/`GP16`/`GP28`/`GP29`, all aligned with `v1.9`.)
8. **Official Board Dimensions (`v1.9`):** `src/nature_center/generate_kicad_project.py` (`v1.9`) generates a **`100.0 × 85.0 mm`** flat-layout board (`Edge.Cuts` `(50, 40)` → `(150, 125)`, 33.4% smaller than `145 × 88 mm`), with `H1–H4` M3 corner holes, `U1` (`17.50 × 33.00 mm`, `15.24 mm` row, `at (60, 48)`, `30.08 mm` gap down to `J1`), `U2` (`21.00 × 51.00 mm` `Pico-UPS-B`, `17.78 mm` row, `at (88, 49.5)` — note `-2.06 mm` bottom overhang to verify), `U3` (`21.00 × 55.95 mm` `Pico-GPS-L76X`, `17.78 mm` row, `at (119, 50.5)`), and a single bottom-edge connector bank (`y = 111.0 mm`, `angle=90.0`, `10 mm` strain-relief line at `y = 115.0 mm`): **`J1`** (`USBC_IN_PH6`, `JST-PH 6P`, `2.00 mm`, PID 6153), **`J2`** (`DOOR_VSYS_2P`), **`J3`** (`BTN_LED_12P`, combined switches + LEDs), and **`J4`** (`BUZZER_2P`). `main()` asserts balanced parentheses in `.kicad_pcb`.

## Key Files to Inspect First

> **Keeping docs in sync:** After any firmware, hardware, pinout, PCB script, or config change, load and follow the project skill **`syncing-docs`** (`.agents/skills/syncing-docs/SKILL.md`) before reporting completion.

| File | Purpose |
| :--- | :--- |
| [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) | Single source of truth for the KiCad 8/9/10 carrier PCB generator (`v1.9`, `100 × 85 mm` flat layout). |
| [`source/usb_msc_test/CMakeLists.txt`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/CMakeLists.txt) | Links `pico_pio_usb`, `tinyusb_host`, `hardware_uart`, `hardware_pwm`, `hardware_i2c`, FatFS, and `hcd_pio_usb.c`; defines `PIO_USB_DP_PIN_DEFAULT=12` and `PIO_USB_USE_TINYUSB`; disables USB/UART stdio. |
| [`source/usb_msc_test/tusb_config.h`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/tusb_config.h) | TinyUSB host-only config (`CFG_TUH_RPI_PIO_USB=1`, `CFG_TUSB_RHPORT1_MODE`, `CFG_TUH_MSC=1`, `CFG_TUH_HUB=1`). |
| [`source/usb_msc_test/gps.c`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/gps.c) | Non-blocking `UART0` (`GP0`/`GP1`, `9600` baud) NMEA `$G*RMC`/`$G*GGA` parser with XOR checksum verification. |
| [`source/usb_msc_test/ups.c`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/ups.c) | `I2C1` (`GP2`/`GP3`, `100 kHz`, internal pull-ups, `5 ms` timeout) `Pico-UPS-B` `INA219` (`0x40`, `0.01 Ω` shunt `R1`, `Cal = 4096`) reader for voltage, signed current/power, and linear SoC estimate. |
| [`source/usb_msc_test/audio.c`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/audio.c) | Non-blocking PWM sequencer (`GP29`, `1 MHz` tick) with 8 named non-repeating `SoundPreset` clips. |
| [`source/usb_msc_test/main.c`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/main.c) | `120 MHz` clock init, `pio1` WS2812 (`GP16`), alternating external LED (`GP28`), `tuh_configure`/`tuh_init` on port `1`, 3 s `TESTLOG.CSV` logger + GPS + UPS + audio integration. |
| [`source/usb_msc_test/diskio.c`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/diskio.c) | FatFS disk driver over `tuh_msc_read10`/`tuh_msc_write10` with `5000 ms` timeout, transfer-tag callback guard, `gps_task`/`audio_task` pump, SCSI `SYNCHRONIZE CACHE (10)` in `CTRL_SYNC`, and GPS UTC `get_fattime()`. |
| [`source/usb_msc_test/third_party/fatfs/source/ffconf.h`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/source/usb_msc_test/third_party/fatfs/source/ffconf.h) | FatFS config (`FF_CODE_PAGE=932`, `FF_USE_LFN=0`, `FF_MIN_SS=FF_MAX_SS=512`, `FF_FS_READONLY=0`, `FF_FS_NORTC=0`). |
| [`source/burn-in-test/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/source/burn-in-test) | Placeholder for hardware burn-in / smoke-test firmware aligned to carrier PCB `v1.9`. |
| [`zensical.toml`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/zensical.toml) | Documentation site configuration, navigation, and Markdown extensions. |

## Standard Build & Verification Commands

```bash
# Rebuild firmware (CMakeCache.txt is already configured for source/usb_msc_test)
cmake --build /home/amtolma/sandbox/nature-center/source/usb_msc_test/build

# Verify firmware size and UF2 output
arm-none-eabi-size /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.elf
ls -lh /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.uf2

# Verify PIO-USB HCD is linked and native RP2040 HCD is compiled out
arm-none-eabi-nm /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/CMakeFiles/usb_msc_test.dir/home/amtolma/opt/pico/pico-sdk/lib/tinyusb/src/portable/raspberrypi/rp2040/hcd_rp2040.c.o | wc -l
arm-none-eabi-nm /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.elf | grep -E " (hcd_init|hcd_configure|pio_usb_host_irq_handler)$"

# Build documentation site
uv run zensical build --clean
```

## Expected Baseline Numbers (Dec 31, 2026 Build)

```text
   text    data     bss     dec     hex filename
  82828       0   13080   95908   176a4 usb_msc_test.elf
```

- `usb_msc_test.uf2`: `155 KB`
- `hcd_rp2040.c.o` symbol count: `0`
- `pio_usb_host_irq_handler`: `T` symbol placed in SRAM (`0x20000184`)
- `GP16` WS2812 byte order: **RGB** (`(r << 16) | (g << 8) | b`) on this Waveshare RP2350-USB-A board.

## Recommended Next Actions for Agents

1. Confirm the re-flashed `usb_msc_test.uf2` now shows **green** blink between writes and brief **amber** write pulses (RGB byte-order fix) with `err_count=0` in `TESTLOG.CSV`.
2. If bench test fails (red fast blink or stuck blue blink), inspect USB-A drive power draw, `GP12`/`GP13` polarity (`PIO_USB_PINOUT_DPDM`), FatFS `FF_CODE_PAGE` (consider `437`), and optional UART debug logging (temporarily redirecting away from GPS `GP0`/`GP1` or disconnecting GPS).
3. Once `hello.txt` passes, implement modular firmware under `source/` (e.g., `source/usb_msc_test`, `source/burn-in-test`, or a dedicated `source/logger/` target) following the [Roadmap](../roadmap.md) and [Qualification Plan](../testing/qualification-plan.md):
   - Reconcile `GP4–GP8` buttons, `GP2`/`GP3` `I2C1` (`→ U2.9/U2.10`, `+3V3` on `U2.36`), `GP9/GP10/GP26–GP28` LEDs, and `GP29` piezo buzzer.
   - Add `UART0` NMEA parser (`RMC`/`GGA`, `9600` baud) on `GP0`/`GP1`.
   - Verify `I2C1` UPS telemetry (`INA219`, `0x40`, `0.01 Ω` shunt) on `GP2`/`GP3` — confirm current polarity and pull-up margin on physical hardware.
   - Implement bounded RAM ring buffer + `f_sync()` CSV logger (`utc_date,utc_time,latitude,longitude,fix_status,sentences,uptime_ms`).
   - Switch `FF_CODE_PAGE` from `932` to `437` and drive `get_fattime()` from GPS UTC when fix is valid.
