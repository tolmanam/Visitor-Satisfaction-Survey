---
icon: lucide/cpu
---

# Hardware Architecture & Power

Each of the **three wall-mountable Visitor Satisfaction Survey enclosures** houses an identical compute, battery-backup, GPS, and user-feedback stack mounted onto a custom carrier PCB (or protoboard equivalent).

## Power & Door Interlock Chain

```mermaid
flowchart LR
    MAINS["UL-Listed 5V\n2.5A / 3A USB-C\nPower Supply"] --> J1["J1: Adafruit USB-C\nBreakout (PID 4090)\n5.1kΩ CC pulldowns\nVBUS / GND only"]
    J1 -->|"VBUS_IN (5V)\nU2 Pin 40"| UPS["Pico-UPS-B\n3.7V Li-Po\n(R13 untouched)"]
    UPS -->|"VSYS_UPS\nU2 Pin 39"| J2["J2: Leo Sales Ltd.\nSPDT Roller Lever\nDoor Interlock\n(COM → NO)"]
    J2 -->|"VSYS_MCU\nDoor closed = ON"| MCU["U1: Waveshare\nRP2350-USB-A\n(5V input)"]
    UPS -.->|"Regulated stack\n40-pin header"| GPS["Pico-GPS-L76K"]
    MCU -->|"5V USB-A VBUS\n(host port)"| FLASH["FAT32 USB-A\nFlash Drive"]
```

!!! important "Safety & Battery Design Rules"
    - **Do not modify `R13`** on the `Pico-UPS-B`. Keep default charging behavior intact.
    - **Only `VBUS` and `GND`** are wired from the Adafruit USB-C Breakout (PID 4090) — its built-in 5.1 kΩ CC pulldowns negotiate 5 V from standard USB-C supplies. Leave `CC1`, `CC2`, `D+`, and `D-` unconnected on `J1`.
    - **Door interlock cuts `VSYS_MCU`, not `VBUS_IN`:** When the enclosure door opens, the SPDT roller lever switch (`COM` → `NO`) disconnects power from the RP2350-USB-A cleanly, preventing accidental shorts or live unplugging during flash-drive swaps.

## Physical Stacking Topology

The **Waveshare RP2350-USB-A** uses a compact `2×09` (`15.24 mm` row spacing) pinout and does **not** directly stack with standard Raspberry Pi Pico HATs. The carrier PCB solves this by placing the MCU socket and the 40-pin HAT stack side by side:

```mermaid
flowchart TB
    subgraph Carrier["Custom Carrier PCB (105 mm × 80 mm, 2-Layer)"]
        direction LR
        subgraph U1BOX["U1: 2×09 Female Socket (15.24 mm)"]
            MCU["Waveshare RP2350-USB-A\n(USB-A facing board edge)"]
        end
        subgraph U2BOX["U2: 2×20 Female Socket (17.78 mm)"]
            UPS["Pico-UPS-B\n(bottom HAT + 3.7V Li-Po)"]
            GPS["Pico-GPS-L76K\n(top HAT)"]
            UPS --- GPS
        end
        subgraph HARN["JST-XH 2.54 mm Field Harnesses"]
            J2["J2 (2P): Door Interlock"]
            J3["J3 (6P): 5× Button Switches"]
            J4["J4 (6P): 5× Button LEDs"]
            J5["J5 (2P): Piezo Buzzer"]
        end
    end
    J1["J1 (1×06): Adafruit USB-C 4090"] --> Carrier
```

## Bill of Materials (Per Unit — ×3 Total)

| Ref / Category | Part Description | Qty / Unit | Key Electrical / Mechanical Notes |
| :--- | :--- | :---: | :--- |
| **Compute (`U1`)** | Waveshare RP2350-USB-A | 1 | `2×09` header, onboard USB-A (`GP12`/`GP13`) + WS2812 (`GP16`). Does **not** stack on Pico HATs. |
| **UPS HAT (`U2`)** | Waveshare Pico-UPS-B + 3.7 V Li-Po | 1 | Bottom of 40-pin stack; `I2C1` telemetry on `GP2`/`GP3`; leave `R13` untouched. |
| **GPS HAT (`U2`)** | Waveshare Pico-GPS-L76K | 1 | Stacked above Pico-UPS-B; `UART0` at `9600` baud on `GP0`/`GP1`. |
| **Power Supply** | UL-listed 5 V 2.5 A / 3 A USB-C wall adapter | 1 | Feeds enclosure through USB-C breakout. |
| **Power Entry (`J1`)** | Adafruit USB-C Breakout (PID 4090) | 1 | 5.1 kΩ CC pulldowns; wire `VBUS` and `GND` only. |
| **Door Interlock (`J2`)** | Leo Sales Ltd. SPDT roller lever switch (Micro Center) | 1 | `COM` → `NO` wired in series on `VSYS` rail (`VSYS_UPS` → `VSYS_MCU`). |
| **Buttons (`J3`, `J4`)** | 24 mm LED arcade buttons | 5 | Active-LOW switch (`INPUT_PULLUP`, `COM` → GND); internal 12 V LED resistor gives subtle 3.3 V glow on direct GPIO drive. |
| **Audio (`J5`)** | Passive piezo buzzer | 1 | Driven directly from `GP29` (`+` to pin, `-` to GND). |
| **Storage** | FAT32-formatted USB-A flash drive | 1 | Plugs into RP2350-USB-A onboard USB-A host port. |
| **Harnesses** | JST-XH 2.54 mm vertical headers + housings | 1 set | Single connector family for all off-board harnesses (friction lock + keyed polarity). |
| **Mounting (`H1–H4`)** | M3 standoffs / screws | 4 | Corner mounting holes inset `4.5 mm` on carrier PCB. |

## Enclosure & Field Considerations

- **LED Brightness at 3.3 V:** The 24 mm arcade buttons include internal resistors sized for 12 V. Driving them directly from 3.3 V RP2350 GPIOs produces a subtle, glare-free glow well suited for indoor nature center exhibits without external MOSFETs or series resistors.
- **Serviceability:** Using keyed **JST-XH (2.54 mm)** connectors on `J2`, `J3`, `J4`, and `J5` lets staff lift out or replace a carrier board cleanly without desoldering panel-mounted buttons, buzzer, or the door switch.
- **Connector Keying Risk:** Both `J3` (button switches) and `J4` (button LEDs) are 6-pin JST-XH connectors in the baseline script. Consider swapping `J4` to a 7-pin JST-XH (pin 7 NC) or adding bold silkscreen (`SW_6P` vs. `LED_6P`) to prevent accidental cross-plugging during assembly.
