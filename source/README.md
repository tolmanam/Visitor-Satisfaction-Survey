# Microcontroller Source (`source/`)

Firmware projects and hardware test sketches for the **Waveshare RP2350-USB-A** live here. Python tooling (such as the KiCad carrier PCB generator) lives separately under [`../src/`](../src/).

| Folder | Purpose | Status |
| :--- | :--- | :--- |
| [`usb_msc_test/`](usb_msc_test/) | Pico SDK + TinyUSB `0.18.0` + Pico-PIO-USB + FatFS integration test (GPS `UART0`, `GP28` LED, `GP29` audio, 3 s `TESTLOG.CSV` logger) | Builds cleanly (`148 KB`); hardware verified (`seq 1–24`, `err_count=0`, 15–16 sats); RGB color-order + safe-write fixes awaiting re-flash |
| [`burn-in-test/`](burn-in-test/) | Hardware burn-in / smoke-test firmware matching carrier PCB `v1.9` pinout | Placeholder — ready for test code |

## Important Hardware Notes

- Follow the authoritative pinout in [`docs/hardware/pinout.md`](../docs/hardware/pinout.md) (`v1.9`, flat non-stacked layout):
  - `GP0` / `GP1`: `Pico-GPS-L76X` `UART0` (`U3.1` `RXD1` ← `TX`, `U3.2` `TXD1` → `RX`, `9600` baud)
  - `GP2` / `GP3`: `Pico-UPS-B` `INA219` `I2C1` (`0x40`, cross-routed on carrier PCB to `U2.9`/`U2.10`; `+3V3` required on `U2.36`)
  - `GP4`–`GP8`: 5× arcade button switches (active-LOW, `INPUT_PULLUP`, `J3.1`–`J3.5`, `SW_COM_GND` on `J3.6`)
  - `GP9`, `GP10`, `GP26`–`GP28`: 5× arcade button LEDs (active-HIGH, `J3.7`–`J3.11`, `LED_GND` on `J3.12`, internal 12 V resistors for 3.3 V direct drive)
  - `GP29`: Passive piezo buzzer (PWM / tone, `J4.1`)
  - `GP12` / `GP13`: Onboard USB-A host (`PIO0`, `120 MHz` `clk_sys`) — interior patch-panel jumper to enclosure wall
  - `GP16`: Onboard WS2812B-0807 RGB LED (`PIO1`)
- **Firmware status:** `usb_msc_test/` uses `GP0`/`GP1` (GPS `UART0`), `GP12`/`GP13` (PIO-USB), `GP16` (WS2812), `GP28` (`LED5_GP28`), and `GP29` (`BUZZER_GP29`) — all aligned with carrier PCB `v1.9` — and builds cleanly under `source/usb_msc_test/build/`. The archived Arduino-Pico smoke test swapped `GP26` (buzzer) and `GP27` (LED); do **not** copy those pins into `burn-in-test/` or production firmware.
- **Power safety:** `RP2350-USB-A` ties USB-C `VBUS`, header `5V` (`VSYS`), and USB-A `VBUS` directly together with no backfeed diode. **Treat the RP2350 USB-C port as a service-only lead when `VSYS_MCU` is off.**
