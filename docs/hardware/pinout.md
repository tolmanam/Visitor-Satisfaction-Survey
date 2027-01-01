---
icon: lucide/cable
---

# Pinout & Smoke-Test Reconciliation

This is the authoritative GPIO mapping for the **carrier PCB (`v1.9`, compact `100 × 85 mm` flat layout) and production firmware**, verified against the official Waveshare schematics and pinout drawings in `docs/assets/`.

![Waveshare RP2350-USB-A Pin Mapping](../assets/RP2350-USB-A-wiring-diagram.svg)

## Authoritative Pin Map (Carrier PCB `v1.9`)

| RP2350 Pin | Net Name | Carrier Ref | Direction / Mode | Function & Electrical Notes |
| :--- | :--- | :--- | :--- | :--- |
| **`5V`** (`VSYS`) | `VSYS_MCU` | `U1.1` ← `J2.2` | Power In | Switched `VSYS` from `Pico-UPS-B` via door interlock (`COM` → `NO`). **Tied directly to USB-C and USB-A `VBUS` on board (no backfeed diode).** |
| **`GND`** | `GND` | `U1.2` | Ground | Common reference plane shared with `U2`, `U3`, `J1`, `J3` (`P6`/`P12`), `J4` (`P2`). |
| **`3V3`** | `+3V3` | `U1.3` → `U2.36` | Power Out | Regulated 3.3 V rail; **must route to `U2.36`** to power `Pico-UPS-B` `INA219` `Vs`. |
| **`GP0`** | `GPS_TX_GP0` | `U1.18` → `U3.1` | `UART0 TX` | RP2350 TX → `Pico-GPS-L76X` `RXD1` (`9600` baud, via `H1` default `UART0` jumper). |
| **`GP1`** | `GPS_RX_GP1` | `U1.17` ← `U3.2` | `UART0 RX` | RP2350 RX ← `Pico-GPS-L76X` `TXD1` (`9600` baud, NMEA `RMC`/`GGA`, via `H2` default `UART0` jumper). |
| **`GP2`** | `UPS_SDA_GP2` | `U1.16` ↔ `U2.9` | `I2C1 SDA` | Cross-routed on carrier PCB to `Pico-UPS-B` `INA219` `SDA` (`U2.9`, silkscreened `GP6` on HAT; `0x40`, `0.01 Ω` shunt `R1`). |
| **`GP3`** | `UPS_SCL_GP3` | `U1.15` → `U2.10` | `I2C1 SCL` | Cross-routed on carrier PCB to `Pico-UPS-B` `INA219` `SCL` (`U2.10`, silkscreened `GP7` on HAT; `0x40`). |
| **`GP4`** | `BTN1_GP4` | `U1.14` ← `J3.1` | Input (`INPUT_PULLUP`) | Arcade button 1 switch (active-LOW, `COM` → `J3.6` `GND`). |
| **`GP5`** | `BTN2_GP5` | `U1.13` ← `J3.2` | Input (`INPUT_PULLUP`) | Arcade button 2 switch (active-LOW, `COM` → `J3.6` `GND`). |
| **`GP6`** | `BTN3_GP6` | `U1.12` ← `J3.3` | Input (`INPUT_PULLUP`) | Arcade button 3 switch (active-LOW, `COM` → `J3.6` `GND`). |
| **`GP7`** | `BTN4_GP7` | `U1.11` ← `J3.4` | Input (`INPUT_PULLUP`) | Arcade button 4 switch (active-LOW, `COM` → `J3.6` `GND`). |
| **`GP8`** | `BTN5_GP8` | `U1.10` ← `J3.5` | Input (`INPUT_PULLUP`) | Arcade button 5 switch (active-LOW, `COM` → `J3.6` `GND`). |
| **`GP9`** | `LED1_GP9` | `U1.9` → `J3.7` | Output (active-HIGH) | Arcade button 1 LED (3.3 V direct drive, internal 12 V resistor; return `J3.12` `GND`). |
| **`GP10`** | `LED2_GP10` | `U1.8` → `J3.8` | Output (active-HIGH) | Arcade button 2 LED (3.3 V direct drive, internal 12 V resistor; return `J3.12` `GND`). |
| **`GP12`** | *(onboard)* | USB-A port | `PIO0` D+ | Reserved **PIO-USB host** `D+` (`R12 = 27 Ω`, `R13 = 1.5 kΩ` pull-up to `3V3`). |
| **`GP13`** | *(onboard)* | USB-A port | `PIO0` D- | Reserved **PIO-USB host** `D-` (`R11 = 27 Ω`, `R10 = NC`). |
| **`GP16`** | *(onboard)* | Onboard LED | `PIO1` SM `0` | Reserved **onboard WS2812B-0807 RGB** status LED (`800 kHz`). |
| **`GP26`** | `LED3_GP26` | `U1.7` → `J3.9` | Output (active-HIGH) | Arcade button 3 LED *(differs from old smoke test — see below)*. |
| **`GP27`** | `LED4_GP27` | `U1.6` → `J3.10` | Output (active-HIGH) | Arcade button 4 LED *(differs from old smoke test — see below)*. |
| **`GP28`** | `LED5_GP28` | `U1.5` → `J3.11` | Output (active-HIGH) | Arcade button 5 LED. |
| **`GP29`** | `BUZZER_GP29` | `U1.4` → `J4.1` | Output (PWM / tone) | Passive piezo buzzer (`+` to `GP29`, `-` to `J4.2` `GND`). |

## RP2350-USB-A GPIO Inventory (From Official Schematic)

Per `docs/assets/RP2350-USB-A-Schematic.pdf`, only 15 of the RP2350A's 30 GPIOs are brought out to `P1` (`2×09` header):

| Category | GPIOs | Notes |
| :--- | :--- | :--- |
| **Exposed on `P1` (15)** | `GP0–GP10`, `GP26–GP29` | Left row (top→bottom, USB-C→USB-A): `5V`, `GND`, `3V3`, `GP29`, `GP28`, `GP27`, `GP26`, `GP10`, `GP9`. Right row: `GP0–GP8`. |
| **Internal onboard (3)** | `GP12`, `GP13`, `GP16` | `GP12`/`GP13` wired to onboard USB-A receptacle; `GP16` wired to WS2812B-0807 RGB LED. |
| **Unexposed / `NC` (12)** | `GP11`, `GP14`, `GP15`, `GP17–GP25` | Not routed to `P1`. *(This is why `Pico-UPS-B`'s alternate `I2C0` jumpers on `GP20`/`GP21` cannot be used with this MCU.)* |

!!! tip "Why `GP2`/`GP3` can drive `Pico-UPS-B` `U2.9`/`U2.10`"
    Because `RP2350-USB-A` (`U1`), `Pico-UPS-B` (`U2`), and `Pico-GPS-L76X` (`U3`) sit flat side by side on the carrier PCB rather than stacking, `U1` pin numbers do not have to match `U2`/`U3` HAT silkscreen labels. On `RP2350-USB-A`, **`GP2`/`GP3` are hardware `I2C1` (`SDA`/`SCL`)**. Neither `Pico-UPS-B` nor `Pico-GPS-L76X` uses `U2.4`/`U2.5`, and `Pico-GPS-L76X` does not use `U2.9`/`U2.10`. Cross-routing `U1 GP2/GP3 → U2.9/U2.10` keeps all five buttons contiguous on **`GP4–GP8`** (right edge) and all five LEDs (`GP9, GP10, GP26–GP28`) plus the buzzer (`GP29`) together on the left edge.

## Smoke-Test vs. Carrier PCB Reconciliation

!!! warning "Old Smoke-Test Script Uses Outdated Wiring"
    The archived **Arduino-Pico smoke-test sketch** (not stored in this repo) used bench jumper wires that do **not** match the carrier PCB header order. Update these constants when creating `source/burn-in-test/` or porting logic into Pico SDK firmware. *(The current `source/usb_msc_test/` test uses `GP0`/`GP1`, `GP2`/`GP3`, `GP12`/`GP13`, `GP16`, `GP28`, and `GP29`, aligned with carrier PCB `v1.9`.)*

| Pin | Old Smoke-Test Wiring | Carrier PCB `v1.9` (Authoritative) | Action Required |
| :--- | :--- | :--- | :--- |
| **`GP2`–`GP3`** | *(unused)* | **`Pico-UPS-B` `INA219` `I2C1` (`SDA`/`SCL`)** | Cross-routed on carrier PCB to `U2.9`/`U2.10` (`0x40`); power `U2.36` from `+3V3`. |
| **`GP4`–`GP8`** | *(unused)* | **Arcade Buttons 1–5 (`BTN1–BTN5`)** | Configure as `INPUT_PULLUP` active-LOW switches (`J3.1–J3.5`). |
| **`GP26`** | Passive piezo buzzer | **Arcade Button 3 LED (`LED3_GP26`)** | Move buzzer to `GP29`; drive Button 3 LED on `GP26`. |
| **`GP27`** | External indicator LED | **Arcade Button 4 LED (`LED4_GP27`)** | Keep as digital output; map to Button 4 LED. |
| **`GP28`** | *(unused)* | **Arcade Button 5 LED (`LED5_GP28`)** | Initialize as active-HIGH output for Button 5 LED. |
| **`GP29`** | *(unused)* | **Passive piezo buzzer (`BUZZER_GP29`)** | Reassign PWM/tone driver here. |
| **`GP16`** | Onboard WS2812 (`millis()` alternation) | **Onboard WS2812 (`pio1` SM `0`)** | No change — keep status LED on `pio1`. |

## Resource Allocation Summary

| RP2350 Peripheral | Owner | Notes |
| :--- | :--- | :--- |
| **`PIO0` (SM 0, 1, 2)** | `Pico-PIO-USB` Host | Handles FS/LS USB TX, RX, and EOP on `GP12`/`GP13`. |
| **`DMA` Channel 0** | `Pico-PIO-USB` Host | Default TX DMA channel (`PIO_USB_DMA_TX_DEFAULT`). |
| **`PIO1` (SM 0)** | WS2812 Status LED | 4-instruction program at `800 kHz` on `GP16`. |
| **`UART0`** | `Pico-GPS-L76X` (`U3`) | `GP0` (TX → `U3.1`) / `GP1` (RX ← `U3.2`) at `9600` baud. **Keep `pico_stdio_uart` disabled.** |
| **`I2C1`** | `Pico-UPS-B` (`U2`, `INA219`) | `GP2` (`SDA`) / `GP3` (`SCL`) cross-routed to `U2.9`/`U2.10` (`HAT GP6`/`GP7`), address `0x40`, powered from `U2.36` (`+3V3`). |
| **`PWM` (planned)** | Passive Piezo Buzzer | `GP29` (`PWM` slice for audio feedback tones). |
