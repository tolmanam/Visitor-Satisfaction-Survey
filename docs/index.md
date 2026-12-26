---
icon: lucide/compass
---

# Nature Center GPS Button-Logging Units

Three wall-mountable, battery-backed **Visitor Satisfaction Survey** enclosures built around the **Waveshare RP2350-USB-A**. Each unit reads a visitor's button press across five 24 mm illuminated arcade buttons, stamps it with GPS UTC date/time/coordinates, and appends a row to a FAT32 USB-A flash drive:

```text
utc_date,utc_time,latitude,longitude,fix_status,sentences,uptime_ms
```

## Project Status

| Subsystem | Status | Notes |
| :--- | :--- | :--- |
| **RP2350 PIO-USB Host Link** | :material-check-circle:{ .lg } **Resolved & Building** | `usb_msc_test.uf2` builds cleanly (`83/83`, `112 KB`, zero warnings). See [USB-A Host Fixes](firmware/usb-msc-fixes.md). |
| **USB-A `hello.txt` Bench Test** | :material-clock-outline: **Ready to Flash** | Awaiting cold-boot FAT32 enumeration & clean desktop mount test on hardware. |
| **Carrier PCB Design (×3)** | :material-wrench: **Generator Ready** | Self-contained KiCad 8/9/10 Python generator script documented in [Carrier PCB](hardware/carrier-pcb.md). |
| **Arduino-Pico Smoke Test** | :material-archive: **Archived** | LED/buzzer/NMEA bring-up validated; note `GP26`/`GP27` pin discrepancy vs. carrier PCB. |
| **GPS / UPS / Survey Logger** | :material-progress-wrench: **Planned** | Next after `hello.txt` MSC qualification. See [Roadmap](roadmap.md). |

!!! tip "For AI Coding Agents"
    If you are an AI agent picking up this repo, start with **[AI Agent Guide](agents/index.md)** (constraints, verified facts, invariants, exact build commands, and known gotchas) and **[llms.txt](agents/llms.txt)** for a compact context dump.

## System Overview

```mermaid
flowchart LR
    PWR["UL-Listed 5V\n2.5A / 3A USB-C"] --> USBC["Adafruit USB-C\nBreakout (PID 4090)\n5.1kΩ CC"]
    USBC -->|VBUS / GND| UPS["Pico-UPS-B\n(3.7V Li-Po, R13 intact)"]
    UPS -->|VSYS_UPS| DOOR["Door Interlock\nSPDT Roller Lever\n(COM → NO)"]
    DOOR -->|VSYS_MCU| MCU["Waveshare\nRP2350-USB-A"]

    GPS["Pico-GPS-L76K\n(40-pin stack)"] <-->|"UART0 (9600)\nGP0 / GP1"| MCU
    UPS <-->|"I2C1 Telemetry\nGP2 / GP3"| MCU

    BTNS["5× Arcade Buttons\n(Active-LOW)"] -->|"GP4–GP8\nJST-XH J3"| MCU
    MCU -->|"GP9, GP10, GP26–28\nJST-XH J4"| LEDS["5× Button LEDs\n(3.3V glow)"]
    MCU -->|"GP29\nJST-XH J5"| BUZ["Passive Piezo\nBuzzer"]
    MCU <-->|"PIO0 USB-A Host\nGP12 (D+) / GP13 (D-)"| FLASH["FAT32 USB-A\nFlash Drive"]
    MCU -->|"PIO1\nGP16"| RGB["Onboard WS2812\nStatus LED"]
```

## Documentation Map

- **For AI Agents**
  - [AI Agent Guide](agents/index.md) — Ground-truth architecture, verified status, non-negotiable constraints, and step-by-step next actions.
  - [Compact Context (`llms.txt`)](agents/llms.txt) — Token-efficient summary for pasting or loading into agent prompts.
- **Hardware**
  - [Hardware Architecture & Power](hardware/architecture.md) — Power chain, door interlock safety cutoff, enclosure notes, and component list.
  - [Pinout & Reconciliation](hardware/pinout.md) — Authoritative RP2350-USB-A pin map, SVG wiring diagram, and smoke-test vs. carrier PCB delta.
  - [Carrier PCB & KiCad Generator](hardware/carrier-pcb.md) — Scaled 105 × 80 mm board SVG, JST-XH harness pinouts, netlist, pre-fab checks, and `generate_kicad_project.py`.
- **Firmware**
  - [Firmware Architecture](firmware/architecture.md) — Pico SDK + TinyUSB 0.18.0 + Pico-PIO-USB + FatFS stack, state machine, and `GP16` LED status codes.
  - [Build & Flash Workflow](firmware/build-and-flash.md) — Crostini toolchain versions, build commands, and UF2 drag-and-drop flashing.
  - [RP2350 PIO-USB Host Fixes](firmware/usb-msc-fixes.md) — Root-cause analysis and verified resolution of the `hcd_*` linker mismatch, rhport `1`, and `120 MHz` clock fixes.
- **Testing & Planning**
  - [Qualification & Test Plan](testing/qualification-plan.md) — `hello.txt` bench test, 4-step thumb-drive qualification plan, and CSV schema specification.
  - [Roadmap](roadmap.md) — Ordered checklist to take all three units from `hello.txt` to field deployment.
