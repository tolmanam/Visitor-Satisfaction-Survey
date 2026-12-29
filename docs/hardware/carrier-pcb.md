---
icon: lucide/circuit-board
---

# Carrier PCB & KiCad Generator

The custom carrier PCB (`rev 1.3`) adapts the non-stackable **Waveshare RP2350-USB-A** to the **40-pin Pico HAT stack** (`Pico-UPS-B` + `Pico-GPS-L76X`) and consolidates all off-board wiring onto keyed **JST-XH (2.54 mm)** headers.

![Carrier PCB Component Layout](../assets/carrier-pcb-layout.svg)

## Board Specifications

| Parameter | Value |
| :--- | :--- |
| **Target CAD** | KiCad `8` / `9` / `10` (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`) |
| **Source Generator** | [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) (`rev 1.3`) |
| **Generated Project** | [`nature_center_carrier/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/nature_center_carrier) |
| **Board Outline (`Edge.Cuts`)** | **`105.0 mm × 80.0 mm`**, 2-layer, `1.6 mm` thickness *(origin at `(50, 40)` mm)* |
| **Mounting Holes (`H1–H4`)** | 4 × M3 (`3.2 mm` NPTH drill), inset `4.5 mm` from each corner |
| **Default Netclass** | `0.3 mm` track, `0.2 mm` clearance, `0.6 / 0.3 mm` via |
| **Power Netclass** | `0.6 mm` track, `0.25 mm` clearance, `0.8 / 0.4 mm` via (`GND`, `VBUS_IN`, `VSYS_UPS`, `VSYS_MCU`, `+3V3`) |
| **Minimum Design Rules** | `0.2 mm` clearance, `0.2 mm` track width, `0.6 / 0.3 mm` via |

## Footprints & Field Harness Pinouts

| Ref | Footprint | KiCad Pos (mm) | Pin-by-Pin Net Assignment |
| :--- | :--- | :--- | :--- |
| **`U1`** | `PinSocket_2x09_P2.54mm_Vertical` (`15.24 mm` row, `17.50 × 33.00 mm`) | `(62.0, 58.0)` | USB-C top (`2.88 mm` overhang), USB-A bottom (`9.80 mm` overhang)<br>Left `1..9`: `5V` (`VSYS_MCU`), `GND`, `+3V3`, `GP29`, `GP28`, `GP27`, `GP26`, `GP10`, `GP9`<br>Right `10..18` (bottom→top): `GP8` (`BTN5`), `GP7` (`BTN4`), `GP6` (`BTN3`), `GP5` (`BTN2`), `GP4` (`BTN1`), `GP3` (`UPS_SCL → U2.10`), `GP2` (`UPS_SDA → U2.9`), `GP1` (`GPS_RX`), `GP0` (`GPS_TX`) |
| **`U2`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row, `21.00 × 55.95 mm` GPS envelope) | `(95.0, 52.0)` | `5.82 mm` top overhang past P1/P40<br>`P1` `GPS_TX_GP0`, `P2` `GPS_RX_GP1`, `P3/8/13/18/23/28/33/38` `GND`, `P9` `UPS_SDA_GP2` *(HAT `GP6`)*, `P10` `UPS_SCL_GP3` *(HAT `GP7`)*, `P36` `+3V3`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`J1`** | `PinSocket_1x06_P2.54mm_Vertical` | `(62.0, 92.0)` | `1` `VBUS_IN`, `2` `GND`, `3–6` `NC` (CC1/CC2/D+/D-) |
| **`J2`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` | `(78.0, 92.0)` | `1` `VSYS_UPS` (`COM`), `2` `VSYS_MCU` (`NO`) |
| **`J3`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` | `(135.0, 52.0)` | `1` `BTN1_GP4`, `2` `BTN2_GP5`, `3` `BTN3_GP6`, `4` `BTN4_GP7`, `5` `BTN5_GP8`, `6` `GND` |
| **`J4`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` | `(135.0, 76.0)` | `1` `LED1_GP9`, `2` `LED2_GP10`, `3` `LED3_GP26`, `4` `LED4_GP27`, `5` `LED5_GP28`, `6` `GND` |
| **`J5`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` | `(135.0, 100.0)` | `1` `BUZZER_GP29` (`+`), `2` `GND` (`-`) |

## Pre-Fabrication Checklist

Before routing traces, pouring copper `GND`, running DRC/ERC, and ordering boards:

- [ ] **Resolve `U1` USB-A vs. `J1` clearance:** With `U1` at `(62.0, 58.0)` and its `9.80 mm` bottom USB-A overhang, the USB-A receptacle ends at `y = 88.12 mm` — only `2.48 mm` above `J1` (`y = 90.60 mm`). Rotate or shift `U1`/`J1` so a thumb drive plugs straight into the board edge without colliding with `J1`.
- [ ] **Verify `U1` silkscreen pin order:** Hold the physical Waveshare RP2350-USB-A (USB-C facing top, USB-A facing bottom) next to footprint `U1` and verify `5V`, `GND`, `3V3`, `GP29`…`GP9` on left and `GP0`…`GP8` on right.
- [ ] **Check `I2C1` pull-ups on `Pico-UPS-B`:** `docs/assets/Pico-UPS-B-Schematic.pdf` shows no external pull-ups on `U2.9`/`U2.10` (`SDA`/`SCL`, cross-routed to `U1` `GP2`/`GP3`). Confirm on a physical board or add `4.7 kΩ` pull-ups to `+3V3` on the carrier PCB.
- [ ] **Verify `Pico-UPS-B` overhang & stack height:** The `Pico-GPS-L76X` envelope is `55.95 mm`, while the reference `Pico-UPS-A` drawing is `60.00 mm` — check `Pico-UPS-B` switch/header overhang, Li-Po clearance, and enclosure lid height.
- [ ] **Consider keying `J3` vs. `J4`:** Both `J3` (switches) and `J4` (LEDs) are 6-pin JST-XH connectors. Either swap `J4` to a **7-pin JST-XH** (pin 7 NC) or add unmistakable silkscreen (`SW_6P` vs. `LED_6P`), pin-1 marks, and wire-color notes.
- [ ] **Pour copper `GND` zones & route `Power` netclass:** Use `0.6 mm`+ traces for `VBUS_IN`, `VSYS_UPS`, `VSYS_MCU`, and `+3V3` (to `U2.36`), and stitch front/back ground planes cleanly around `U1`, `U2`, and `J1–J5`.
- [ ] **Run KiCad ERC & DRC:** Record zero blocking errors before exporting Gerbers.

## Regenerating the KiCad Project

Rather than duplicating the script in the docs, maintain the single source of truth at [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) and run it from the repository root:

```bash
python3 src/nature_center/generate_kicad_project.py
```

This regenerates `./nature_center_carrier/` with the `.kicad_pro`, `.kicad_sch`, and `.kicad_pcb` files ready to open in KiCad 8/9/10.
