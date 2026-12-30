---
icon: lucide/circuit-board
---

# Carrier PCB & KiCad Generator

The custom carrier PCB (`v1.9`) uses a **compact `100 × 85 mm` flat, non-stacked layout** (33.4% smaller than `v1.8` and inside the `≤ 100 × 100 mm` low-cost prototype tier) so nothing is cantilevered sideways in the enclosure, reducing socket strain and keeping the GPS patch antenna clear of the UPS/Li-Po battery. It adapts the **Waveshare RP2350-USB-A** (`15.24 mm` row spacing) alongside separate flat 40-pin sockets for **Pico-UPS-B** and **Pico-GPS-L76X** (`17.78 mm` row spacing), combines all 5× button switches and LEDs into a single **12-pin `JST-XH` (`J3`)**, uses a **6-pin `JST-PH` (`2.00 mm`)** socket (`J1`) for the **Adafruit PID 6153** panel-mount USB-C power cable, and lines up **`J1–J4`** cleanly along the bottom edge.

![Carrier PCB Component Layout](../assets/carrier-pcb-layout.svg)

## Board Specifications

| Parameter | Value |
| :--- | :--- |
| **Target CAD** | KiCad `8` / `9` / `10` (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`) |
| **Source Generator** | [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) (`v1.9`) |
| **Generated Project** | [`nature_center_carrier/`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/tree/main/nature_center_carrier) |
| **Board Outline (`Edge.Cuts`)** | **`100.0 mm × 85.0 mm`**, 2-layer, `1.6 mm` thickness *(origin at `(50, 40)` mm → `(150, 125)` mm; fits `≤ 100 × 100 mm` prototype pricing tier)* |
| **Mounting Holes (`H1–H4`)** | 4 × M3 (`3.2 mm` NPTH drill), inset `4.5 mm` from each corner (`(54.5, 44.5)`, `(145.5, 44.5)`, `(54.5, 120.5)`, `(145.5, 120.5)`) |
| **Strain-Relief Margin** | `10 mm` bottom-edge margin (`Cmts.User` dashed line at `y = 115.0 mm`, `1.55 mm` below `J2–J4`, silkscreen label at `y = 121.5 mm`) |
| **Default Netclass** | `0.3 mm` track, `0.2 mm` clearance, `0.6 / 0.3 mm` via |
| **Power Netclass** | `0.6 mm` track, `0.25 mm` clearance, `0.8 / 0.4 mm` via (`GND`, `VBUS_IN`, `VSYS_UPS`, `VSYS_MCU`, `+3V3`) |
| **Minimum Design Rules** | `0.2 mm` clearance, `0.2 mm` track width, `0.6 / 0.3 mm` via |
| **Generator Sanity Check** | `main()` asserts balanced parentheses in the generated `.kicad_pcb` (`angle` clause fixed to KiCad `(at x y angle)` syntax in `v1.7.1`) |

## Footprints & Field Harness Pinouts

| Ref | Footprint | KiCad Pos / Angle | Pin-by-Pin Net Assignment |
| :--- | :--- | :--- | :--- |
| **`U1`** | `PinSocket_2x09_P2.54mm_Vertical` (`15.24 mm` row, `17.50 × 33.00 mm`) | `(60.0, 48.0)`, `0°` | `x = 58.87–76.37`, `y = 45.12–78.12 mm`; USB-C top (`2.88 mm` overhang, service-only when `VSYS` off), USB-A bottom (`9.80 mm` overhang → interior patch-panel jumper)<br>Left `1..9`: `5V` (`VSYS_MCU`), `GND`, `+3V3`, `GP29`, `GP28`, `GP27`, `GP26`, `GP10`, `GP9`<br>Right `10..18` (bottom→top): `GP8` (`BTN5`), `GP7` (`BTN4`), `GP6` (`BTN3`), `GP5` (`BTN2`), `GP4` (`BTN1`), `GP3` (`UPS_SCL → U2.10`), `GP2` (`UPS_SDA → U2.9`), `GP1` (`GPS_RX`), `GP0` (`GPS_TX`) |
| **`U2`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row, `21.00 × 51.00 mm` `Pico-UPS-B`) | `(88.0, 49.5)`, `0°` | `x = 86.39–107.39`, `y = 44.70–95.70 mm` (`10.02 mm` gap to `U1`; `top_overhang=4.80 mm`, check `-2.06 mm` bottom overhang)<br>`P9` `UPS_SDA_GP2` *(HAT `GP6`)*, `P10` `UPS_SCL_GP3` *(HAT `GP7`)*, `P36` `+3V3`, `P38` `GND`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`U3`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row, `21.00 × 55.95 mm` `Pico-GPS-L76X`) | `(119.0, 50.5)`, `0°` | `x = 117.39–138.39`, `y = 44.68–100.63 mm` (`10.00 mm` gap to `U2`; `top_overhang=5.82 mm`, `bot_overhang=1.87 mm`), antenna clear of UPS/Li-Po<br>`P1` `GPS_TX_GP0`, `P2` `GPS_RX_GP1`, `P38` `GND`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`J1`** | `Connector_JST:JST_PH_B6B-PH-K_1x06_P2.00mm_Vertical` (`USBC_IN_PH6`) | `(63.0, 111.0)`, `90°` | `x = 61.05–74.95`, `y = 108.20–112.70 mm` (mating **Adafruit PID 6153** panel-mount USB-C cable; `2.00 mm` pitch prevents cross-plugging into `JST-XH` `J2–J4`)<br>`1` `VBUS_IN` *(Red)*, `2` `GND` *(Black)*, `3` `NC` *(White `D-`)*, `4` `NC` *(Blue `D+`)*, `5` `NC` *(Green `CC1`)*, `6` `NC` *(Yellow `CC2`)* — internal `5.1 kΩ` `Rd` pulldowns already in cable |
| **`J2`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` (`DOOR_VSYS_2P`) | `(83.0, 111.0)`, `90°` | `x = 80.55–87.99`, `y = 107.70–113.45 mm` (`5.60 mm` gap to `J1`)<br>`1` `VSYS_UPS` (`COM`), `2` `VSYS_MCU` (`NO`) — switches `VSYS`, never `GND` |
| **`J3`** | `JST_XH_B12B-XH-A_1x12_P2.54mm_Vertical` (`BTN_LED_12P`) | `(96.0, 111.0)`, `90°` | `x = 93.55–126.39`, `y = 107.70–113.45 mm` (`5.56 mm` gap to `J2`, `7.07 mm` below `U3`)<br>`1–5` `BTN1_GP4..BTN5_GP8`, `6` `GND` *(SW common)*, `7–11` `LED1_GP9`, `LED2_GP10`, `LED3_GP26`, `LED4_GP27`, `LED5_GP28`, `12` `GND` *(LED return)* |
| **`J4`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` (`BUZZER_2P`) | `(134.0, 111.0)`, `90°` | `x = 131.55–138.99`, `y = 107.70–113.45 mm` (`5.16 mm` gap to `J3`)<br>`1` `BUZZER_GP29` (`+`), `2` `GND` (`-`) |

## Enclosure Patch-Panel & Service-Port Plan

- **USB-A flash drive:** Route a short, strain-relieved USB-A jumper from `U1`'s onboard USB-A receptacle to an interior enclosure **patch panel** so staff never push directly on the RP2350-USB-A PCB socket. With `U1` upright, there is **`30.08 mm`** between `U1`'s bottom edge (`y = 78.12 mm`) and `J1` (`y = 108.20 mm`). If your USB-A plug body exceeds ~25 mm, use a right-angle/low-profile plug or rotate `U1` `180°` so the USB-A port exits off the top edge.
- **USB-C console/UF2 port:** Treat `U1`'s onboard USB-C port as a **service-only lead** used only when the door interlock is open (`VSYS_MCU` off).

## Pre-Fabrication Checklist

Before routing traces, pouring copper zones, running DRC/ERC, and ordering boards:

- [ ] **Verify `J1` (PID 6153 `JST-PH 6P`) physical pin-1 wire order & current draw:** Before ordering PCBs, continuity-check an actual PID 6153 cable to confirm `1=Red (VBUS)`, `2=Black (GND)`, `3=White (D-)`, `4=Blue (D+)`, `5=Green (CC1)`, `6=Yellow (CC2)`, and confirm peak RP2350 + GPS + `Pico-UPS-B` charge draw stays comfortably under JST-PH's ~2 A rating. *(Do **not** add external `5.1 kΩ` CC resistors — Adafruit confirmed in forum topic `224718` that PID 6153 has internal `5.1 kΩ` `Rd` pulldowns molded in.)*
- [ ] **Check USB-A jumper plug depth below `U1`:** Confirm your short USB-A patch-panel jumper plug (plus bend radius) fits in the **`30.08 mm`** gap between `U1` (`y = 78.12 mm`) and `J1` (`y = 108.20 mm`) — or rotate `U1` `180°` to exit straight off the top edge.
- [ ] **Confirm `U2` / `U3` flat socket net assignments & bottom overhang:** Double-check all `U2` (`Pico-UPS-B`) and `U3` (`Pico-GPS-L76X`) pins against physical boards (including whether `U2` needs additional `GND` pins `P3/8/13/18/23/28/33` tied, and note `U2`'s `board_h=51.00 mm` with `top_overhang=4.80 mm` yields a `-2.06 mm` `bot_overhang` past `P20`/`P21` in the silkscreen/fab box — even at the `60.00 mm` `Pico-UPS-A` reference length it still clears `J2/J3` by `~3 mm`).
- [ ] **Verify `U1` silkscreen pin order:** Hold the physical Waveshare RP2350-USB-A (USB-C facing top, USB-A facing bottom) next to footprint `U1` and verify `5V`, `GND`, `3V3`, `GP29`…`GP9` on left and `GP0`…`GP8` on right.
- [ ] **Check `I2C1` pull-ups on `Pico-UPS-B`:** `docs/assets/Pico-UPS-B-Schematic.pdf` shows no external pull-ups on `U2.9`/`U2.10` (`SDA`/`SCL`, cross-routed to `U1` `GP2`/`GP3`). Confirm on a physical board or add `4.7 kΩ` pull-ups to `+3V3` on the carrier PCB.
- [ ] **Confirm `J2` vs. `J4` labeling:** Combining buttons and LEDs into `J3` (`BTN_LED_12P`) eliminates the old twin-6P cross-plugging risk; just verify `J2` (`DOOR_VSYS_2P`) and `J4` (`BUZZER_2P`) silkscreen labels stay unmistakable when rotated `90°`.
- [ ] **Add `GND` / `VBUS_IN` copper pours & route `Power` netclass:** Add continuous `GND` and `VBUS_IN` copper pours, use `0.6 mm`+ traces for `VSYS_UPS`, `VSYS_MCU`, and `+3V3` (to `U2.36`), and stitch front/back ground planes cleanly around `U1`, `U2`, `U3`, and `J1–J4`.
- [ ] **Run KiCad ERC & DRC:** Record zero blocking errors before exporting Gerbers.
- [ ] **Bench-test USB-A patch cable & interlock:** Validate the interior USB-A patch-panel jumper with `FatFs` and verify clean door-interlock power-down behavior.

## Regenerating the KiCad Project

Maintain the single source of truth at [`src/nature_center/generate_kicad_project.py`](https://github.com/tolmanam/Visitor-Satisfaction-Survey/blob/main/src/nature_center/generate_kicad_project.py) and run it from the repository root:

```bash
python3 src/nature_center/generate_kicad_project.py
```

This regenerates `./nature_center_carrier/` with the `.kicad_pro`, `.kicad_sch`, and `.kicad_pcb` files ready to open in KiCad 8/9/10.
