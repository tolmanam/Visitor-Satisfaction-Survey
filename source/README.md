# Microcontroller Source (`source/`)

Firmware projects and hardware test sketches for the **Waveshare RP2350-USB-A** live here. Python tooling (such as the KiCad carrier PCB generator) lives separately under [`../src/`](../src/).

| Folder | Purpose | Status |
| :--- | :--- | :--- |
| [`usb_msc_test/`](usb_msc_test/) | Pico SDK + TinyUSB `0.18.0` + Pico-PIO-USB + FatFS host test (`hello.txt` writer) | Builds cleanly (`83/83`, `112 KB`); awaiting bench test |
| [`burn-in-test/`](burn-in-test/) | Hardware burn-in / smoke-test firmware matching carrier PCB `rev 1.3` pinout | Placeholder — ready for test code |

## Important Hardware Notes

- Follow the authoritative pinout in [`docs/hardware/pinout.md`](../docs/hardware/pinout.md) (`rev 1.3`):
  - `GP0` / `GP1`: GPS `UART0` (`TX` → `RXD1`, `RX` ← `TXD1`, `9600` baud)
  - `GP2` / `GP3`: `Pico-UPS-B` `INA219` `I2C1` (`0x40`, cross-routed on carrier PCB to `U2.9`/`U2.10`; `+3V3` required on `U2.36`)
  - `GP4`–`GP8`: 5× arcade button switches (active-LOW, `INPUT_PULLUP`)
  - `GP9`, `GP10`, `GP26`–`GP28`: 5× arcade button LEDs (active-HIGH)
  - `GP29`: Passive piezo buzzer (PWM / tone)
  - `GP12` / `GP13`: Onboard USB-A host (`PIO0`, `120 MHz` `clk_sys`)
  - `GP16`: Onboard WS2812B-0807 RGB LED (`PIO1`)
- **Power safety:** `RP2350-USB-A` ties USB-C `VBUS`, header `5V` (`VSYS`), and USB-A `VBUS` directly together with no backfeed diode. **Never connect a laptop to USB-C while `VSYS_MCU` is powered.**
