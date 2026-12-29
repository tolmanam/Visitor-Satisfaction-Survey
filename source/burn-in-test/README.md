# Burn-In Test (`source/burn-in-test/`)

Placeholder for the hardware burn-in / smoke-test firmware verifying buttons, LEDs, passive piezo buzzer, GPS `UART0`, `Pico-UPS-B` `I2C1` (`INA219` `0x40`), and USB-A logging on carrier PCB `rev 1.3`.

## Pin Assignments to Use

Do **not** copy pin constants from the older archived Arduino-Pico smoke test (which put the buzzer on `GP26` and an external LED on `GP27`). Use the authoritative mapping in [`docs/hardware/pinout.md`](../../docs/hardware/pinout.md):

- `GP0` / `GP1` — `Pico-GPS-L76X` `UART0` (`9600` baud)
- `GP2` / `GP3` — `Pico-UPS-B` `INA219` `I2C1` (`SDA`/`SCL`, `0x40`, cross-routed to `U2.9`/`U2.10`; requires `+3V3` on `U2.36`)
- `GP4`–`GP8` — 5× arcade button switches (active-LOW, `INPUT_PULLUP`)
- `GP9`, `GP10`, `GP26`–`GP28` — 5× arcade button LEDs (active-HIGH)
- `GP29` — Passive piezo buzzer (PWM / tone)
- `GP12` / `GP13` — Onboard USB-A host (`PIO0`)
- `GP16` — Onboard WS2812B-0807 RGB LED (`PIO1`)

> **Warning:** Never plug a laptop into the RP2350-USB-A's USB-C port while `VSYS_MCU` is powered (no backfeed diode).
