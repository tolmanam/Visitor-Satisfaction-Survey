---
icon: lucide/cable
---

# Pinout & Smoke-Test Reconciliation

This is the authoritative GPIO mapping for the **carrier PCB and production firmware**.

![Waveshare RP2350-USB-A Pin Mapping](../assets/RP2350-USB-A-wiring-diagram.svg)

## Authoritative Pin Map

| RP2350 Pin | Net Name | Carrier Ref | Direction / Mode | Function & Electrical Notes |
| :--- | :--- | :--- | :--- | :--- |
| **`5V`** | `VSYS_MCU` | `U1.1` ← `J2.2` | Power In | Switched `VSYS` from `Pico-UPS-B` via door interlock (`COM` → `NO`). |
| **`GND`** | `GND` | `U1.2` | Ground | Common reference plane shared with `U2`, `J1`, `J3`, `J4`, `J5`. |
| **`3V3`** | `+3V3` | `U1.3` | Power Out | Regulated 3.3 V rail (labeled on carrier netlist). |
| **`GP0`** | `GPS_TX_GP0` | `U1.18` → `U2.1` | `UART0 TX` | GPS module serial transmit (`9600` baud). |
| **`GP1`** | `GPS_RX_GP1` | `U1.17` ← `U2.2` | `UART0 RX` | GPS module serial receive (`9600` baud, NMEA `RMC`/`GGA`). |
| **`GP2`** | `UPS_SDA_GP2` | `U1.16` ↔ `U2.4` | `I2C1 SDA` | `Pico-UPS-B` battery/power telemetry data. |
| **`GP3`** | `UPS_SCL_GP3` | `U1.15` → `U2.5` | `I2C1 SCL` | `Pico-UPS-B` battery/power telemetry clock. |
| **`GP4`** | `BTN1_GP4` | `U1.14` ← `J3.1` | Input (`INPUT_PULLUP`) | Arcade button 1 switch (active-LOW, `COM` → `GND`). |
| **`GP5`** | `BTN2_GP5` | `U1.13` ← `J3.2` | Input (`INPUT_PULLUP`) | Arcade button 2 switch (active-LOW, `COM` → `GND`). |
| **`GP6`** | `BTN3_GP6` | `U1.12` ← `J3.3` | Input (`INPUT_PULLUP`) | Arcade button 3 switch (active-LOW, `COM` → `GND`). |
| **`GP7`** | `BTN4_GP7` | `U1.11` ← `J3.4` | Input (`INPUT_PULLUP`) | Arcade button 4 switch (active-LOW, `COM` → `GND`). |
| **`GP8`** | `BTN5_GP8` | `U1.10` ← `J3.5` | Input (`INPUT_PULLUP`) | Arcade button 5 switch (active-LOW, `COM` → `GND`). |
| **`GP9`** | `LED1_GP9` | `U1.9` → `J4.1` | Output (active-HIGH) | Arcade button 1 LED (3.3 V direct drive, internal 12 V resistor). |
| **`GP10`** | `LED2_GP10` | `U1.8` → `J4.2` | Output (active-HIGH) | Arcade button 2 LED (3.3 V direct drive, internal 12 V resistor). |
| **`GP12`** | *(onboard)* | USB-A port | `PIO0` D+ | Reserved **PIO-USB host** `D+` (`PIO_USB_DP_PIN_DEFAULT=12`). |
| **`GP13`** | *(onboard)* | USB-A port | `PIO0` D- | Reserved **PIO-USB host** `D-` (`PIO_USB_PINOUT_DPDM` = `DP+1`). |
| **`GP16`** | *(onboard)* | Onboard LED | `PIO1` SM `0` | Reserved **onboard WS2812 RGB** status LED (`800 kHz`). |
| **`GP26`** | `LED3_GP26` | `U1.7` → `J4.3` | Output (active-HIGH) | Arcade button 3 LED *(differs from archived smoke test — see below)*. |
| **`GP27`** | `LED4_GP27` | `U1.6` → `J4.4` | Output (active-HIGH) | Arcade button 4 LED *(differs from archived smoke test — see below)*. |
| **`GP28`** | `LED5_GP28` | `U1.5` → `J4.5` | Output (active-HIGH) | Arcade button 5 LED. |
| **`GP29`** | `BUZZER_GP29` | `U1.4` → `J5.1` | Output (PWM / tone) | Passive piezo buzzer (`+` to `GP29`, `-` to `GND`). |

## Smoke-Test vs. Carrier PCB Reconciliation

!!! warning "Pin Assignment Delta (`GP26`–`GP29`)"
    The archived **Arduino-Pico smoke-test sketch** used bench jumper wires that do **not** match the carrier PCB header order. Update these constants when porting the `SoundPreset` buzzer sequencer and button LED logic into the Pico SDK firmware.

| Pin | Archived Arduino-Pico Smoke Test | Carrier PCB (Authoritative) | Action Required |
| :--- | :--- | :--- | :--- |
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
| **`UART0`** | `Pico-GPS-L76K` | `GP0`/`GP1` at `9600` baud. **Keep `pico_stdio_uart` disabled.** |
| **`I2C1`** | `Pico-UPS-B` | `GP2`/`GP3` telemetry bus. |
| **`PWM` (planned)** | Passive Piezo Buzzer | `GP29` (`PWM` slice for audio feedback tones). |
