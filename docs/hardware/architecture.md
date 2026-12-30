---
icon: lucide/cpu
---

# Hardware Architecture & Power

Each of the **three wall-mountable Visitor Satisfaction Survey enclosures** houses an identical compute, battery-backup, GPS, and user-feedback stack mounted onto a custom carrier PCB (or protoboard equivalent).

## Power & Door Interlock Chain

```mermaid
flowchart LR
    MAINS["UL-Listed 5V\n2.5A / 3A USB-C\nPower Supply"] --> J1["J1: Adafruit PID 6153\nPanel-Mount USB-C → JST-PH 6P\nInternal 5.1kΩ CC Rd\nVBUS / GND only"]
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
    - **Only `VBUS` and `GND`** are wired from the Adafruit PID 6153 panel-mount USB-C cable (`JST-PH 6P`, `2.00 mm` pitch) — its molded panel-mount end already includes internal `5.1 kΩ` `Rd` pulldown resistors on `CC1`/`CC2` (confirmed by Adafruit support in forum topic `224718`) so standard USB-C supplies negotiate 5 V. Leave pins 3–6 (`D-`, `D+`, `CC1`, `CC2`) unconnected on `J1` — **do not add external `5.1 kΩ` resistors in parallel.**
    - **Door interlock cuts `VSYS_MCU`, not `VBUS_IN` or `GND`:** Keep `GND` continuous. When the enclosure door opens, the SPDT roller lever switch (`COM` → `NO`) disconnects `VSYS` from the RP2350-USB-A cleanly, preventing accidental shorts or live unplugging during flash-drive swaps.

## Flat, Non-Stacked Board Topology

The **Waveshare RP2350-USB-A** uses a compact `2×09` (`15.24 mm` row spacing) pinout and cannot directly stack with 40-pin Pico boards (`17.78 mm` row spacing). Rather than stacking or cantilevering modules sideways in the enclosure, carrier PCB `v1.9` places **`U1`, `U2`, and `U3` flat side by side** and aligns **all four off-board connectors (`J1–J4`) along one bottom edge** — fitting cleanly inside **`100 × 85 mm`** (33.4% smaller than `145 × 88 mm` and within the `≤ 100 × 100 mm` low-cost prototype tier):

```mermaid
flowchart TB
    subgraph Carrier["Custom Carrier PCB v1.9 (100 mm × 85 mm, 2-Layer Flat Layout)"]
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
        subgraph HARN["Bottom-Edge Connector Bank (10 mm strain relief)"]
            J1["J1 (JST-PH 6P, 2.0 mm): USBC_IN_PH6"]
            J2["J2 (JST-XH 2P): DOOR_VSYS_2P"]
            J3["J3 (JST-XH 12P): BTN_LED_12P"]
            J4["J4 (JST-XH 2P): BUZZER_2P"]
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
| **Power Entry (`J1`)** | Adafruit PID 6153 USB-C Screw Panel Mount → 6-pin JST-PH (`2.00 mm`) | 1 | Mounts in ~11–13.5 mm round hole (up to ~7 mm wall); internal `5.1 kΩ` `Rd` pulldowns on `CC1`/`CC2`; wire `VBUS_IN` (Red, pin 1) and `GND` (Black, pin 2) only. `JST-PH` prevents cross-plugging into `JST-XH` (`J2–J4`). Verify total draw stays comfortably under JST-PH's 2 A rating. |
| **Door Interlock (`J2`)** | Leo Sales Ltd. SPDT roller lever switch (Micro Center) | 1 | `COM` → `NO` wired in series on `VSYS` rail (`VSYS_UPS` → `VSYS_MCU`), never `GND`. |
| **Buttons & LEDs (`J3`)** | 24 mm LED arcade buttons (combined `BTN_LED_12P`) | 5 | Active-LOW switches (`J3.1–5`, return `J3.6` `GND`) + 3.3 V direct-drive LEDs (`J3.7–11`, return `J3.12` `GND`; internal 12 V resistors). |
| **Audio (`J4`)** | Passive piezo buzzer (`BUZZER_2P`) | 1 | Driven directly from `GP29` (`+` to `J4.1`, `-` to `J4.2` `GND`). |
| **Storage & Jumper** | FAT32 USB-A flash drive + short USB-A patch-panel jumper | 1 | Short, strain-relieved jumper connects `U1` onboard USB-A port to an interior enclosure patch panel. |
| **Harnesses** | `1× JST-PH 6P` (`J1`) + `JST-XH` `2P/12P/2P` (`J2–J4`) vertical headers | 1 set | All four connectors share one bottom-edge bank with a `10 mm` strain-relief margin. |
| **Mounting (`H1–H4`)** | M3 standoffs / screws | 4 | Corner mounting holes inset `4.5 mm` on the `100 × 85 mm` carrier PCB. |

## Enclosure & Field Considerations

- **LED Brightness at 3.3 V:** The 24 mm arcade buttons include internal resistors sized for 12 V. Driving them directly from 3.3 V RP2350 GPIOs produces a subtle, glare-free glow well suited for indoor nature center exhibits without external MOSFETs or series resistors.
- **Serviceability:** Using keyed **JST-PH / JST-XH** connectors on `J1–J4` lets staff lift out or replace a carrier board cleanly without desoldering panel-mounted buttons, buzzer, power jack, or the door switch.
- **Built-in Connector Keying:** Combining switches and LEDs onto a single 12-pin **`JST-XH` (`J3`)** eliminates the old twin 6-pin cross-plugging risk; `J1` (`2.00 mm` `JST-PH 6P`) cannot fit any `JST-XH` header (`2.54 mm`), leaving only `J2` (`DOOR_VSYS_2P`) and `J4` (`BUZZER_2P`) as 2-pin sockets — keep those clearly labeled during assembly.
