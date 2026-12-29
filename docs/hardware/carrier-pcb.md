---
icon: lucide/circuit-board
---

# Carrier PCB & KiCad Generator

The custom carrier PCB (`v1.7.1`) uses a **flat, non-stacked layout** so nothing is cantilevered sideways in the enclosure, reducing socket strain and keeping the GPS patch antenna clear of the UPS/Li-Po battery. It adapts the **Waveshare RP2350-USB-A** (`15.24 mm` row spacing) alongside separate flat 40-pin sockets for **Pico-UPS-B** and **Pico-GPS-L76X** (`17.78 mm` row spacing), and groups all off-board wiring into a bottom-edge **JST-XH (2.54 mm)** harness bank.

![Carrier PCB Component Layout](../assets/carrier-pcb-layout.svg)

## Board Specifications

| Parameter | Value |
| :--- | :--- |
| **Target CAD** | KiCad `8` / `9` / `10` (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`) |
| **Source Generator** | [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) (`v1.7.1`) |
| **Generated Project** | [`nature_center_carrier/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/nature_center_carrier) |
| **Board Outline (`Edge.Cuts`)** | **`145.0 mm × 88.0 mm`**, 2-layer, `1.6 mm` thickness *(origin at `(50, 40)` mm → `(195, 128)` mm)* |
| **Mounting Holes (`H1–H4`)** | 4 × M3 (`3.2 mm` NPTH drill), inset `4.5 mm` from each corner (`(54.5, 44.5)`, `(190.5, 44.5)`, `(54.5, 123.5)`, `(190.5, 123.5)`) |
| **Strain-Relief Margin** | `10–12 mm` bottom-edge margin (`Cmts.User` dashed line at `y = 116.0 mm`, silkscreen label at `y = 124.0 mm`) |
| **Default Netclass** | `0.3 mm` track, `0.2 mm` clearance, `0.6 / 0.3 mm` via |
| **Power Netclass** | `0.6 mm` track, `0.25 mm` clearance, `0.8 / 0.4 mm` via (`GND`, `VBUS_IN`, `VSYS_UPS`, `VSYS_MCU`, `+3V3`) |
| **Minimum Design Rules** | `0.2 mm` clearance, `0.2 mm` track width, `0.6 / 0.3 mm` via |
| **Generator Sanity Check** | `main()` asserts balanced parentheses in the generated `.kicad_pcb` (`angle` clause fixed to KiCad `(at x y angle)` syntax in `v1.7.1`) |

## Footprints & Field Harness Pinouts

| Ref | Footprint | KiCad Pos / Angle | Pin-by-Pin Net Assignment |
| :--- | :--- | :--- | :--- |
| **`U1`** | `PinSocket_2x09_P2.54mm_Vertical` (`15.24 mm` row, `17.50 × 33.00 mm`) | `(62.0, 56.0)`, `0°` | USB-C top (`2.88 mm` overhang, service-only when `VSYS` off), USB-A bottom (`9.80 mm` overhang → interior patch-panel jumper)<br>Left `1..9`: `5V` (`VSYS_MCU`), `GND`, `+3V3`, `GP29`, `GP28`, `GP27`, `GP26`, `GP10`, `GP9`<br>Right `10..18` (bottom→top): `GP8` (`BTN5`), `GP7` (`BTN4`), `GP6` (`BTN3`), `GP5` (`BTN2`), `GP4` (`BTN1`), `GP3` (`UPS_SCL → U2.10`), `GP2` (`UPS_SDA → U2.9`), `GP1` (`GPS_RX`), `GP0` (`GPS_TX`) |
| **`U2`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row, `21.00 × 51.00 mm` `Pico-UPS-B`) | `(98.0, 50.0)`, `0°` | Flat socket (`top_overhang=4.80 mm`; see pre-fab check below on bottom overhang)<br>`P9` `UPS_SDA_GP2` *(HAT `GP6`)*, `P10` `UPS_SCL_GP3` *(HAT `GP7`)*, `P36` `+3V3`, `P38` `GND`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`U3`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row, `21.00 × 55.95 mm` `Pico-GPS-L76X`) | `(136.0, 50.0)`, `0°` | Flat socket (`top_overhang=5.82 mm`, `bot_overhang=1.87 mm`), antenna clear of UPS/Li-Po<br>`P1` `GPS_TX_GP0`, `P2` `GPS_RX_GP1`, `P38` `GND`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`J1`** | `Module_Breakout:Adafruit_USB_C_4090` (`1×06` + outline + 2× M2 `2.05 mm` NPTH) | `(173.0, 62.0)`, `180°` | Body rotated toward right edge (`x = 171.60–187.00 mm`, `y = 47.70–63.60 mm`; M2 holes at `(184.5, 50.5)` and `(184.5, 60.8)`)<br>`1` `VBUS_IN`, `2` `GND`, `3–6` `NC` (onboard 5.1 kΩ CC pulldowns) |
| **`J2`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` (`DOOR_VSYS_2P`) | `(66.0, 108.0)`, `90°` | `1` `VSYS_UPS` (`COM`), `2` `VSYS_MCU` (`NO`) — switches `VSYS`, never `GND` |
| **`J3`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` (`BTN_SW_6P`) | `(86.0, 108.0)`, `90°` | `1` `BTN1_GP4`, `2` `BTN2_GP5`, `3` `BTN3_GP6`, `4` `BTN4_GP7`, `5` `BTN5_GP8`, `6` `GND` |
| **`J4`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` (`BTN_LED_6P`) | `(118.0, 108.0)`, `90°` | `1` `LED1_GP9`, `2` `LED2_GP10`, `3` `LED3_GP26`, `4` `LED4_GP27`, `5` `LED5_GP28`, `6` `GND` |
| **`J5`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` (`BUZZER_2P`) | `(152.0, 108.0)`, `90°` | `1` `BUZZER_GP29` (`+`), `2` `GND` (`-`) |

## Enclosure Patch-Panel & Service-Port Plan

- **USB-A flash drive:** Route a short, strain-relieved USB-A jumper from `U1`'s onboard USB-A receptacle to an interior enclosure **patch panel** so staff never push directly on the RP2350-USB-A PCB socket.
- **USB-C console/UF2 port:** Treat `U1`'s onboard USB-C port as a **service-only lead** used only when the door interlock is open (`VSYS_MCU` off).

## Pre-Fabrication Checklist

Before routing traces, pouring copper zones, running DRC/ERC, and ordering boards:

- [ ] **Verify `J1` clearance in KiCad PCB Editor / DRC:** Check the rotated PID 4090 outline (`x = 171.60–187.00 mm`, `y = 47.70–63.60 mm`) and M2 holes (`(184.5, 50.5)`, `(184.5, 60.8)`) against `H2` (`(190.5, 44.5)` — `4.74 mm` corner-to-center, `8.49 mm` hole-to-hole), `H4`, and the right `Edge.Cuts` border (`x = 195.0 mm`).
- [ ] **Confirm `U2` / `U3` flat socket net assignments & bottom overhang:** Double-check all `U2` (`Pico-UPS-B`) and `U3` (`Pico-GPS-L76X`) pins against physical boards (including whether `U2` needs additional `GND` pins `P3/8/13/18/23/28/33` tied, and note `U2`'s `board_h=51.00 mm` with `top_overhang=4.80 mm` yields a `-2.06 mm` `bot_overhang` past `P20`/`P21` in the silkscreen/fab box — check physical `Pico-UPS-B` length against the `60.00 mm` `Pico-UPS-A` reference drawing).
- [ ] **Verify `U1` silkscreen pin order:** Hold the physical Waveshare RP2350-USB-A (USB-C facing top, USB-A facing bottom) next to footprint `U1` and verify `5V`, `GND`, `3V3`, `GP29`…`GP9` on left and `GP0`…`GP8` on right.
- [ ] **Check `I2C1` pull-ups on `Pico-UPS-B`:** `docs/assets/Pico-UPS-B-Schematic.pdf` shows no external pull-ups on `U2.9`/`U2.10` (`SDA`/`SCL`, cross-routed to `U1` `GP2`/`GP3`). Confirm on a physical board or add `4.7 kΩ` pull-ups to `+3V3` on the carrier PCB.
- [ ] **Confirm `J3` vs. `J4` keying:** Both `J3` (`BTN_SW_6P`) and `J4` (`BTN_LED_6P`) are 6-pin JST-XH connectors. Confirm silkscreen labels are unmistakable (or swap `J4` to a 7-pin JST-XH with pin 7 NC) and verify `J2–J5` bottom-edge housing clearance above the `10–12 mm` strain-relief line.
- [ ] **Add `GND` / `VBUS_IN` copper pours & route `Power` netclass:** Add continuous `GND` and `VBUS_IN` copper pours, use `0.6 mm`+ traces for `VSYS_UPS`, `VSYS_MCU`, and `+3V3` (to `U2.36`), and stitch front/back ground planes cleanly around `U1`, `U2`, `U3`, and `J1–J5`.
- [ ] **Run KiCad ERC & DRC:** Record zero blocking errors before exporting Gerbers.
- [ ] **Bench-test USB-A patch cable & interlock:** Validate the interior USB-A patch-panel jumper with `FatFs` and verify clean door-interlock power-down behavior.

## Regenerating the KiCad Project

Maintain the single source of truth at [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) and run it from the repository root:

```bash
python3 src/nature_center/generate_kicad_project.py
```

This regenerates `./nature_center_carrier/` with the `.kicad_pro`, `.kicad_sch`, and `.kicad_pcb` files ready to open in KiCad 8/9/10.
