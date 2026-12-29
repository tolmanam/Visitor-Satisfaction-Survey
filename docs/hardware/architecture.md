---
icon: lucide/cpu
---

# Hardware Architecture & Power

Each of the **three wall-mountable Visitor Satisfaction Survey enclosures** houses an identical compute, battery-backup, GPS, and user-feedback stack mounted onto a custom carrier PCB (or protoboard equivalent).

## Power & Door Interlock Chain

```mermaid
flowchart LR
    MAINS["UL-Listed 5V\n2.5A / 3A USB-C\nPower Supply"] --> J1["J1: Adafruit USB-C\nBreakout (PID 4090)\n5.1kΩ CC pulldowns\nVBUS / GND only"]
    J1 -->|"VBUS_IN (5V)\nU2/U3 Pin 40"| UPS["U2: Pico-UPS-B\n3.7V Li-Po\n(INA219 0x40)"]
    UPS -->|"VSYS_UPS\nU2 Pin 39"| J2["J2: Leo Sales Ltd.\nSPDT Roller Lever\nDoor Interlock\n(COM → NO)"]
    J2 -->|"VSYS_MCU\nDoor closed = ON"| MCU["U1: Waveshare\nRP2350-USB-A\n(5V input)"]
    MCU -->|"+3V3 (U2 Pin 36)\nINA219 Vs"| UPS
    UPS -->|"VSYS_UPS\nU3 Pin 39"| GPS["U3: Pico-GPS-L76X\n(flat socket)"]
    MCU -->|"5V USB-A VBUS\n(patch-panel jumper)"| FLASH["FAT32 USB-A\nFlash Drive"]
```

!!! danger "No Backfeed Protection on `RP2350-USB-A` `VSYS`"
    Per `docs/assets/RP2350-USB-A-Schematic.pdf`, the onboard **USB-C `VBUS`**, header **`5V` (`VSYS`)**, and **USB-A `VBUS`** are all tied **directly** together with **no Schottky diode**. **Keep the RP2350 USB-C port as a service-only lead and never plug a laptop into it while `VSYS_MCU` is powered** (open the enclosure door interlock or unplug `J2` first). Put a label with this warning inside each enclosure.

!!! important "Safety & Battery Design Rules"
    - **`Pico-UPS-B` schematic details (from `docs/assets/Pico-UPS-B-Schematic.pdf`):** Uses `ETA6003` charger (`U1`, `R3=2 kΩ`, `R4=500 Ω`), `S8261` + `8205` Li-Po protection (`U2`/`M1`), and `INA219` telemetry (`A0=A1=GND` → **7-bit address `0x40`**, `0.01 Ω` shunt `R1`) on header pins **`U2.9`/`U2.10`** (`HAT GP6`/`GP7`). On the carrier PCB, these are cross-routed to **`U1` `GP2`/`GP3` (`I2C1`)** so `GP4–GP8` stay contiguous for buttons. *Note: earlier notes said "leave `R13` untouched on `Pico-UPS-B`," but `Pico-UPS-B-Schematic.pdf` has no `R13` (`R13` is the 1.5 kΩ USB-A `D+` pull-up on `RP2350-USB-A` and a 1 kΩ LED resistor on `Pico-GPS-L76X`).*
    - **Power `U2.36` (`+3V3`):** `Pico-UPS-B`'s `INA219` `Vs` is fed from `U2.36` (`3V3`). Verify whether external `4.7 kΩ` I2C pull-ups to `+3V3` are populated on the physical `Pico-UPS-B` (none are shown on the schematic PDF).
    - **Only `VBUS` and `GND`** are wired from the Adafruit USB-C Breakout (PID 4090) — its built-in 5.1 kΩ CC pulldowns negotiate 5 V from standard USB-C supplies. Leave `CC1`, `CC2`, `D+`, and `D-` unconnected on `J1`.
    - **Door interlock cuts `VSYS_MCU`, not `VBUS_IN` or `GND`:** Keep `GND` continuous. When the enclosure door opens, the SPDT roller lever switch (`COM` → `NO`) disconnects `VSYS` from the RP2350-USB-A cleanly, preventing accidental shorts or live unplugging during flash-drive swaps.

## Flat, Non-Stacked Board Topology

The **Waveshare RP2350-USB-A** uses a compact `2×09` (`15.24 mm` row spacing) pinout and cannot directly stack with 40-pin Pico boards (`17.78 mm` row spacing). Rather than stacking or cantilevering modules sideways in the enclosure, carrier PCB `v1.7.1` places **`U1`, `U2`, and `U3` flat side by side** — reducing socket strain and keeping the GPS patch antenna clear of the UPS/Li-Po battery:

```mermaid
flowchart TB
    subgraph Carrier["Custom Carrier PCB v1.7.1 (145 mm × 88 mm, 2-Layer Flat Layout)"]
        direction LR
        subgraph U1BOX["U1: 2×09 Socket (15.24 mm)"]
            MCU["Waveshare RP2350-USB-A\n(USB-A jumper → patch panel;\nUSB-C service-only lead)"]
        end
        subgraph U2BOX["U2: 2×20 Socket (17.78 mm)"]
            UPS["Pico-UPS-B\n(flat + 3.7V Li-Po)"]
        end
        subgraph U3BOX["U3: 2×20 Socket (17.78 mm)"]
            GPS["Pico-GPS-L76X\n(flat; antenna clear of Li-Po)"]
        end
        J1["J1 (1×06, 180°): Adafruit USB-C 4090\nRight edge • M2 holes • VBUS/GND"]
        subgraph HARN["Bottom-Edge JST-XH 2.54 mm Bank (10–12 mm strain relief)"]
            J2["J2 (2P): DOOR_VSYS_2P"]
            J3["J3 (6P): BTN_SW_6P"]
            J4["J4 (6P): BTN_LED_6P"]
            J5["J5 (2P): BUZZER_2P"]
        end
    end
```

## Bill of Materials (Per Unit — ×3 Total)

| Ref / Category | Part Description | Qty / Unit | Key Electrical / Mechanical Notes |
| :--- | :--- | :---: | :--- |
| **Compute (`U1`)** | Waveshare RP2350-USB-A | 1 | `17.50 × 33.00 mm`, `2×09` header (`15.24 mm` row), onboard USB-C (service-only when `VSYS` off) + USB-A (`GP12`/`GP13`) + WS2812B-0807 (`GP16`). Cannot stack on 40-pin Pico boards. |
| **UPS HAT (`U2`)** | Waveshare Pico-UPS-B + 3.7 V Li-Po | 1 | Flat `2×20` socket (`17.78 mm` row); `INA219` (`0x40`, `0.01 Ω` shunt) on `U2.9`/`U2.10` (`HAT GP6`/`GP7`) cross-routed to `U1` `GP2`/`GP3` (`I2C1`), powered by `U2.36` (`+3V3`). |
| **GPS HAT (`U3`)** | Waveshare Pico-GPS-L76X (`L76K`/`L76B`) | 1 | `21.00 × 55.95 mm`, flat `2×20` socket (`17.78 mm` row) kept clear of the UPS/Li-Po battery; `UART0` (`9600` baud) on `GP0`→`U3.1` (`RXD1`) / `GP1`←`U3.2` (`TXD1`); local `RT9193-33` LDO from `VSYS_UPS` (`U3.39`); `BAT1` backup cell keeps ephemeris/RTC warm. |
| **Power Supply** | UL-listed 5 V 2.5 A / 3 A USB-C wall adapter | 1 | Feeds enclosure through USB-C breakout. |
| **Power Entry (`J1`)** | Adafruit USB-C Breakout (PID 4090) | 1 | 5.1 kΩ CC pulldowns; wire `VBUS_IN` and `GND` only; rotated `180°` toward right edge with 2× M2 mounting holes. |
| **Door Interlock (`J2`)** | Leo Sales Ltd. SPDT roller lever switch (Micro Center) | 1 | `COM` → `NO` wired in series on `VSYS` rail (`VSYS_UPS` → `VSYS_MCU`), never `GND`. |
| **Buttons (`J3`, `J4`)** | 24 mm LED arcade buttons | 5 | Active-LOW switch (`INPUT_PULLUP`, `COM` → GND); internal 12 V LED resistor gives subtle 3.3 V glow on direct GPIO drive. |
| **Audio (`J5`)** | Passive piezo buzzer | 1 | Driven directly from `GP29` (`+` to pin, `-` to GND). |
| **Storage & Jumper** | FAT32 USB-A flash drive + short USB-A patch-panel jumper | 1 | Short, strain-relieved jumper connects `U1` onboard USB-A port to an interior enclosure patch panel. |
| **Harnesses** | JST-XH 2.54 mm vertical headers + housings | 1 set | Grouped into a bottom-edge bank (`J2–J5`) with a `10–12 mm` strain-relief margin. |
| **Mounting (`H1–H4`)** | M3 standoffs / screws | 4 | Corner mounting holes inset `4.5 mm` on the `145 × 88 mm` carrier PCB. |

## Enclosure & Field Considerations

- **LED Brightness at 3.3 V:** The 24 mm arcade buttons include internal resistors sized for 12 V. Driving them directly from 3.3 V RP2350 GPIOs produces a subtle, glare-free glow well suited for indoor nature center exhibits without external MOSFETs or series resistors.
- **Serviceability:** Using keyed **JST-XH (2.54 mm)** connectors on `J2`, `J3`, `J4`, and `J5` lets staff lift out or replace a carrier board cleanly without desoldering panel-mounted buttons, buzzer, or the door switch.
- **Connector Keying Risk:** Both `J3` (button switches) and `J4` (button LEDs) are 6-pin JST-XH connectors in the baseline script. Consider swapping `J4` to a 7-pin JST-XH (pin 7 NC) or verifying the bold silkscreen (`BTN_SW_6P` vs. `BTN_LED_6P`) prevents accidental cross-plugging during assembly.
