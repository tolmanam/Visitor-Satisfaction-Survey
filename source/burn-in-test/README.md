# Burn-In Test (`source/burn-in-test/`)

Placeholder for the hardware burn-in / smoke-test firmware verifying buttons, LEDs, passive piezo buzzer, GPS `UART0`, `Pico-UPS-B` `I2C1` (`INA219` `0x40`), and USB-A logging on carrier PCB `v1.9`.

## Pin Assignments to Use

Do **not** copy pin constants from the older archived Arduino-Pico smoke test (which put the buzzer on `GP26` and an external LED on `GP27`). Use the authoritative mapping in [`docs/hardware/pinout.md`](../../docs/hardware/pinout.md):

- `GP0` / `GP1` — `Pico-GPS-L76X` `UART0` (`9600` baud, flat socket `U3.1`/`U3.2`)
- `GP2` / `GP3` — `Pico-UPS-B` `INA219` `I2C1` (`SDA`/`SCL`, `0x40`, cross-routed to flat socket `U2.9`/`U2.10`; requires `+3V3` on `U2.36`)
- `GP4`–`GP8` — 5× arcade button switches (active-LOW, `INPUT_PULLUP`, `J3.1`–`J3.5`, `SW_COM_GND` on `J3.6`)
- `GP9`, `GP10`, `GP26`–`GP28` — 5× arcade button LEDs (active-HIGH, `J3.7`–`J3.11`, `LED_GND` on `J3.12`, internal 12 V resistors for 3.3 V direct drive)
- `GP29` — Passive piezo buzzer (PWM / tone, `J4.1`)
- `GP12` / `GP13` — Onboard USB-A host (`PIO0`, `120 MHz` `clk_sys`)
- `GP16` — Onboard WS2812B-0807 RGB LED (`PIO1`)

> **Warning:** Never plug a laptop into the RP2350-USB-A's USB-C port while `VSYS_MCU` is powered (no backfeed diode — service-only lead with door interlock open / `VSYS_MCU` off).
