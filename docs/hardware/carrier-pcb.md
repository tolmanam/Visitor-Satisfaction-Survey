---
icon: lucide/circuit-board
---

# Carrier PCB & KiCad Generator

The custom carrier PCB adapts the non-stackable **Waveshare RP2350-USB-A** to the **40-pin Pico HAT stack** (`Pico-UPS-B` + `Pico-GPS-L76K`) and consolidates all off-board wiring onto keyed **JST-XH (2.54 mm)** headers.

![Carrier PCB Component Layout](../assets/carrier-pcb-layout.svg)

## Board Specifications

| Parameter | Value |
| :--- | :--- |
| **Target CAD** | KiCad `8` / `9` / `10` (`.kicad_pro`, `.kicad_sch`, `.kicad_pcb`) |
| **Board Outline (`Edge.Cuts`)** | **`105.0 mm × 80.0 mm`**, 2-layer, `1.6 mm` thickness *(origin at `(50, 40)` mm)* |
| **Mounting Holes (`H1–H4`)** | 4 × M3 (`3.2 mm` NPTH drill), inset `4.5 mm` from each corner |
| **Default Netclass** | `0.3 mm` track, `0.2 mm` clearance, `0.6 / 0.3 mm` via |
| **Power Netclass** | `0.6 mm` track, `0.25 mm` clearance, `0.8 / 0.4 mm` via (`GND`, `VBUS_IN`, `VSYS_UPS`, `VSYS_MCU`, `+3V3`) |
| **Minimum Design Rules** | `0.2 mm` clearance, `0.2 mm` track width, `0.6 / 0.3 mm` via |

!!! note "Docstring vs. Generated Outline"
    The Python generator script docstring describes the board as `100 mm × 80 mm`, while `make_pcb()` actually draws **`105.0 mm × 80.0 mm`** (`bw = 105.0`, `bh = 80.0`). Use **`105 × 80 mm`** when checking enclosure standoffs and clearance.

## Footprints & Field Harness Pinouts

| Ref | Footprint | KiCad Pos (mm) | Pin-by-Pin Net Assignment |
| :--- | :--- | :--- | :--- |
| **`U1`** | `PinSocket_2x09_P2.54mm_Vertical` (`15.24 mm` row) | `(62.0, 56.0)` | Left `1..9`: `5V` (`VSYS_MCU`), `GND`, `+3V3`, `GP29`, `GP28`, `GP27`, `GP26`, `GP10`, `GP9`<br>Right `10..18` (bottom→top): `GP8`, `GP7`, `GP6`, `GP5`, `GP4`, `GP3`, `GP2`, `GP1`, `GP0` |
| **`U2`** | `PinSocket_2x20_P2.54mm_Vertical` (`17.78 mm` row) | `(95.0, 52.0)` | `P1` `GPS_TX_GP0`, `P2` `GPS_RX_GP1`, `P3/8/13/18/23/28/33/38` `GND`, `P4` `UPS_SDA_GP2`, `P5` `UPS_SCL_GP3`, `P39` `VSYS_UPS`, `P40` `VBUS_IN` |
| **`J1`** | `PinSocket_1x06_P2.54mm_Vertical` | `(62.0, 92.0)` | `1` `VBUS_IN`, `2` `GND`, `3–6` `NC` (CC1/CC2/D+/D-) |
| **`J2`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` | `(78.0, 92.0)` | `1` `VSYS_UPS` (`COM`), `2` `VSYS_MCU` (`NO`) |
| **`J3`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` | `(135.0, 52.0)` | `1` `BTN1_GP4`, `2` `BTN2_GP5`, `3` `BTN3_GP6`, `4` `BTN4_GP7`, `5` `BTN5_GP8`, `6` `GND` |
| **`J4`** | `JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical` | `(135.0, 76.0)` | `1` `LED1_GP9`, `2` `LED2_GP10`, `3` `LED3_GP26`, `4` `LED4_GP27`, `5` `LED5_GP28`, `6` `GND` |
| **`J5`** | `JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical` | `(135.0, 100.0)` | `1` `BUZZER_GP29` (`+`), `2` `GND` (`-`) |

## Pre-Fabrication Checklist

Before routing traces, pouring copper `GND`, and ordering boards:

- [ ] **Verify `U1` silkscreen pin order:** Hold the physical Waveshare RP2350-USB-A next to footprint `U1` (USB-A facing the top edge) and verify printed labels (`5V`, `GND`, `3V3`, `GP29`…`GP9` on left; `GP0`…`GP8` on right) match pad assignments.
- [ ] **Check USB-A & USB-C overhang clearance:** Position `U1` near a board edge (or maintain clear keepout in front of both USB ports) so the flash drive and USB-C flashing cable do not collide with `U2` or the JST-XH housings.
- [ ] **Consider keying `J3` vs. `J4`:** Both `J3` (switches) and `J4` (LEDs) are 6-pin JST-XH connectors. Either swap `J4` to a **7-pin JST-XH** (pin 7 NC) or add unmistakable silkscreen (`SW_6P` vs. `LED_6P`).
- [ ] **Pour copper `GND` zones & route `Power` netclass:** Use `0.6 mm`+ traces for `VBUS_IN`, `VSYS_UPS`, and `VSYS_MCU`, and stitch front/back ground planes cleanly around `U1`, `U2`, and `J1–J5`.
- [ ] **Verify `U2` mechanical stack height & Li-Po clearance:** Confirm the stacked `Pico-UPS-B` + `Pico-GPS-L76K` assembly clears the enclosure lid and M3 standoffs.

## KiCad Project Generator Script

Save as `generate_kicad_project.py` and run `python3 generate_kicad_project.py` to create `./nature_center_carrier/` with the `.kicad_pro`, `.kicad_sch`, and `.kicad_pcb` files ready to open in KiCad 8/9/10.

??? note "Expand `generate_kicad_project.py` (full generator script)"

    ```python
    #!/usr/bin/env python3
    """
    Generates a complete KiCad 8/9/10 project (nature_center_carrier) for the
    Nature Center GPS Button-Logging Carrier Board with:
      - U1: Waveshare RP2350-USB-A (2x 1x09 2.54mm female sockets, 15.24mm row spacing)
      - U2: 40-pin Pico Stack (2x 1x20 2.54mm female sockets, 17.78mm row spacing)
      - J1: Adafruit USB-C Breakout PID 4090 (1x06 2.54mm female socket)
      - J2: Door Interlock Roller-Lever Switch (1x02 JST-XH 2.54mm vertical header)
      - J3: 5x Arcade Button Switches (1x06 JST-XH 2.54mm vertical header)
      - J4: 5x Arcade Button LEDs (1x06 JST-XH 2.54mm vertical header)
      - J5: Passive Piezo Buzzer (1x02 JST-XH 2.54mm vertical header)
      - H1-H4: 4x M3 Mounting Holes
    """

    import os
    import uuid

    PROJECT_DIR = "nature_center_carrier"
    PROJECT_NAME = "nature_center_carrier"


    def uid():
        return str(uuid.uuid4())


    NETS = [
        (0, ""),
        (1, "GND"),
        (2, "VBUS_IN"),
        (3, "VSYS_UPS"),
        (4, "VSYS_MCU"),
        (5, "+3V3"),
        (6, "GPS_TX_GP0"),
        (7, "GPS_RX_GP1"),
        (8, "UPS_SDA_GP2"),
        (9, "UPS_SCL_GP3"),
        (10, "BTN1_GP4"),
        (11, "BTN2_GP5"),
        (12, "BTN3_GP6"),
        (13, "BTN4_GP7"),
        (14, "BTN5_GP8"),
        (15, "LED1_GP9"),
        (16, "LED2_GP10"),
        (17, "LED3_GP26"),
        (18, "LED4_GP27"),
        (19, "LED5_GP28"),
        (20, "BUZZER_GP29"),
    ]
    NET_MAP = {name: idx for idx, name in NETS}


    def make_pro():
        return """{
      "board": {
        "design_settings": {
          "defaults": {
            "board_outline_line_width": 0.15,
            "copper_line_width": 0.25,
            "copper_text_size_h": 1.5,
            "copper_text_size_v": 1.5,
            "copper_text_thickness": 0.3,
            "other_line_width": 0.15,
            "silk_line_width": 0.15,
            "silk_text_size_h": 1.0,
            "silk_text_size_v": 1.0,
            "silk_text_thickness": 0.15
          },
          "rules": {
            "min_clearance": 0.2,
            "min_track_width": 0.2,
            "min_via_diameter": 0.6,
            "min_via_drill": 0.3
          }
        }
      },
      "meta": {
        "filename": "nature_center_carrier.kicad_pro",
        "version": 1
      },
      "net_settings": {
        "classes": [
          {
            "clearance": 0.2,
            "name": "Default",
            "track_width": 0.3,
            "via_diameter": 0.6,
            "via_drill": 0.3
          },
          {
            "clearance": 0.25,
            "name": "Power",
            "nets": ["GND", "VBUS_IN", "VSYS_UPS", "VSYS_MCU", "+3V3"],
            "track_width": 0.6,
            "via_diameter": 0.8,
            "via_drill": 0.4
          }
        ]
      },
      "schematic": {
        "meta": {
          "version": 1
        }
      }
    }
    """


    def sch_label(name, x, y, angle=0):
        return f"""  (label "{name}" (at {x:.2f} {y:.2f} {angle}) (fields_autoplaced yes)
        (effects (font (size 1.27 1.27)) (justify left bottom))
        (uuid "{uid()}")
      )"""


    def sch_text(txt, x, y):
        return f"""  (text "{txt}" (exclude_from_sim no) (at {x:.2f} {y:.2f} 0)
        (effects (font (size 1.5 1.5)) (justify left))
        (uuid "{uid()}")
      )"""


    def make_sch():
        blocks = [
            ("U1: Waveshare RP2350-USB-A (2x 1x09 Socket)", 30, 30, [
                ("1: 5V", "VSYS_MCU"),
                ("2: GND", "GND"),
                ("3: 3V3", "+3V3"),
                ("4: GP29 (Buzzer)", "BUZZER_GP29"),
                ("5: GP28 (LED5)", "LED5_GP28"),
                ("6: GP27 (LED4)", "LED4_GP27"),
                ("7: GP26 (LED3)", "LED3_GP26"),
                ("8: GP10 (LED2)", "LED2_GP10"),
                ("9: GP9 (LED1)", "LED1_GP9"),
                ("10: GP8 (BTN5)", "BTN5_GP8"),
                ("11: GP7 (BTN4)", "BTN4_GP7"),
                ("12: GP6 (BTN3)", "BTN3_GP6"),
                ("13: GP5 (BTN2)", "BTN2_GP5"),
                ("14: GP4 (BTN1)", "BTN1_GP4"),
                ("15: GP3 (UPS_SCL)", "UPS_SCL_GP3"),
                ("16: GP2 (UPS_SDA)", "UPS_SDA_GP2"),
                ("17: GP1 (GPS_RX)", "GPS_RX_GP1"),
                ("18: GP0 (GPS_TX)", "GPS_TX_GP0"),
            ]),
            ("U2: 40-Pin Pico Stack (UPS-B + GPS-L76K)", 125, 30, [
                ("Pin 1: GP0 (UART0_TX)", "GPS_TX_GP0"),
                ("Pin 2: GP1 (UART0_RX)", "GPS_RX_GP1"),
                ("Pin 3: GND", "GND"),
                ("Pin 4: GP2 (I2C1_SDA)", "UPS_SDA_GP2"),
                ("Pin 5: GP3 (I2C1_SCL)", "UPS_SCL_GP3"),
                ("Pin 38: GND", "GND"),
                ("Pin 39: VSYS (UPS Out)", "VSYS_UPS"),
                ("Pin 40: VBUS (5V In)", "VBUS_IN"),
            ]),
            ("J1: Adafruit USB-C Breakout (PID 4090)", 125, 95, [
                ("1: VBUS", "VBUS_IN"),
                ("2: GND", "GND"),
                ("3-6: CC1/CC2/D+/D- (NC)", ""),
            ]),
            ("J2: Door Interlock Switch (1x02 JST-XH)", 125, 130, [
                ("1: COM (VSYS from UPS)", "VSYS_UPS"),
                ("2: NO (Switched 5V to MCU)", "VSYS_MCU"),
            ]),
            ("J3: 5x Arcade Button Switches (1x06 JST-XH)", 220, 30, [
                ("1: BTN1_NO", "BTN1_GP4"),
                ("2: BTN2_NO", "BTN2_GP5"),
                ("3: BTN3_NO", "BTN3_GP6"),
                ("4: BTN4_NO", "BTN4_GP7"),
                ("5: BTN5_NO", "BTN5_GP8"),
                ("6: COM_GND", "GND"),
            ]),
            ("J4: 5x Arcade Button LEDs (1x06 JST-XH)", 220, 85, [
                ("1: LED1+", "LED1_GP9"),
                ("2: LED2+", "LED2_GP10"),
                ("3: LED3+", "LED3_GP26"),
                ("4: LED4+", "LED4_GP27"),
                ("5: LED5+", "LED5_GP28"),
                ("6: LED_GND", "GND"),
            ]),
            ("J5: Passive Piezo Buzzer (1x02 JST-XH)", 220, 140, [
                ("1: BUZZER+", "BUZZER_GP29"),
                ("2: BUZZER-", "GND"),
            ]),
        ]

        items = []
        for title, bx, by, pins in blocks:
            items.append(sch_text(title, bx, by))
            for i, (pin_desc, net) in enumerate(pins):
                py = by + 5.08 + i * 3.81
                items.append(sch_text(pin_desc, bx + 2.54, py))
                if net:
                    items.append(sch_label(net, bx + 55.0, py))

        body = "\n".join(items)
        return f"""(kicad_sch
      (version 20231120)
      (generator "nature_center_carrier_gen")
      (generator_version "1.0")
      (uuid "{uid()}")
      (paper "A4")
      (title_block
        (title "Nature Center GPS Button-Logging Carrier PCB")
        (date "2026-12-26")
        (rev "1.0")
        (comment 1 "Waveshare RP2350-USB-A + Pico-UPS-B + Pico-GPS-L76K")
        (comment 2 "JST-XH 2.54mm Field Harnesses + Door Interlock Switch")
      )
    {body}
    )
    """


    def pad_thru(num, x, y, net_name, drill=1.0, size=1.7, shape="oval"):
        net_id = NET_MAP.get(net_name, 0)
        if num == "1" and shape == "oval":
            shape = "rect"
        return f"""    (pad "{num}" thru_hole {shape} (at {x:.3f} {y:.3f}) (size {size:.2f} {size:.2f}) (drill {drill:.2f})
          (layers "*.Cu" "*.Mask")
          (net {net_id} "{net_name}")
          (uuid "{uid()}")
        )"""


    def fp_silk_rect(x1, y1, x2, y2, layer="F.SilkS", width=0.15):
        lines = []
        pts = [(x1, y1, x2, y1), (x2, y1, x2, y2), (x2, y2, x1, y2), (x1, y2, x1, y1)]
        for ax, ay, bx, by in pts:
            lines.append(
                f'    (fp_line (start {ax:.3f} {ay:.3f}) (end {bx:.3f} {by:.3f}) '
                f'(stroke (width {width}) (type solid)) (layer "{layer}") (uuid "{uid()}"))'
            )
        return "\n".join(lines)


    def fp_text(kind, text, x, y, layer="F.SilkS"):
        return (
            f'    (fp_text {kind} "{text}" (at {x:.3f} {y:.3f}) (layer "{layer}")\n'
            f'      (effects (font (size 1.0 1.0) (thickness 0.15)))\n'
            f'      (uuid "{uid()}")\n'
            f'    )'
        )


    def make_footprint_dual_row(ref, val, lib_name, x, y, rows, row_spacing, pin_nets, silk_pad=1.5):
        pads = []
        for i in range(rows):
            px = 0.0
            py = i * 2.54
            pads.append(pad_thru(str(i + 1), px, py, pin_nets[i]))
        for i in range(rows):
            px = row_spacing
            py = (rows - 1 - i) * 2.54
            pads.append(pad_thru(str(rows + i + 1), px, py, pin_nets[rows + i]))

        h = (rows - 1) * 2.54
        outline = fp_silk_rect(-silk_pad, -silk_pad, row_spacing + silk_pad, h + silk_pad)
        t_ref = fp_text("reference", ref, row_spacing / 2.0, -3.2)
        t_val = fp_text("value", val, row_spacing / 2.0, h + 3.2, "F.Fab")

        return f"""  (footprint "{lib_name}" (layer "F.Cu")
        (at {x:.3f} {y:.3f})
        (uuid "{uid()}")
    {t_ref}
    {t_val}
    {outline}
    {chr(10).join(pads)}
      )"""


    def make_footprint_single_row(ref, val, lib_name, x, y, pin_nets, is_jst=True):
        pads = []
        for i, net in enumerate(pin_nets):
            pads.append(pad_thru(str(i + 1), 0.0, i * 2.54, net))

        h = (len(pin_nets) - 1) * 2.54
        if is_jst:
            outline = fp_silk_rect(-2.45, -2.45, 3.30, h + 2.45)
        else:
            outline = fp_silk_rect(-1.40, -1.40, 1.40, h + 1.40)

        t_ref = fp_text("reference", ref, 0.5, -4.0)
        t_val = fp_text("value", val, 0.5, h + 4.0, "F.Fab")

        return f"""  (footprint "{lib_name}" (layer "F.Cu")
        (at {x:.3f} {y:.3f})
        (uuid "{uid()}")
    {t_ref}
    {t_val}
    {outline}
    {chr(10).join(pads)}
      )"""


    def make_mounting_hole(ref, x, y):
        return f"""  (footprint "MountingHole:MountingHole_3.2mm_M3" (layer "F.Cu")
        (at {x:.3f} {y:.3f})
        (uuid "{uid()}")
    {fp_text("reference", ref, 0, -3.5)}
        (pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2)
          (layers "*.Cu" "*.Mask")
          (uuid "{uid()}")
        )
      )"""


    def make_pcb():
        nets_decl = "\n".join([f'  (net {idx} "{name}")' for idx, name in NETS])

        # Board outline: 105mm x 80mm on Edge.Cuts (origin at 50, 40)
        bx, by, bw, bh = 50.0, 40.0, 105.0, 80.0
        edge_lines = []
        corners = [
            (bx, by, bx + bw, by),
            (bx + bw, by, bx + bw, by + bh),
            (bx + bw, by + bh, bx, by + bh),
            (bx, by + bh, bx, by),
        ]
        for x1, y1, x2, y2 in corners:
            edge_lines.append(
                f'  (gr_line (start {x1:.2f} {y1:.2f}) (end {x2:.2f} {y2:.2f}) '
                f'(stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))'
            )

        u1_nets = [
            "VSYS_MCU", "GND", "+3V3", "BUZZER_GP29", "LED5_GP28",
            "LED4_GP27", "LED3_GP26", "LED2_GP10", "LED1_GP9",
            "BTN5_GP8", "BTN4_GP7", "BTN3_GP6", "BTN2_GP5", "BTN1_GP4",
            "UPS_SCL_GP3", "UPS_SDA_GP2", "GPS_RX_GP1", "GPS_TX_GP0",
        ]
        u1 = make_footprint_dual_row(
            "U1", "Waveshare_RP2350_USB_A",
            "Connector_PinSocket_2.54mm:PinSocket_2x09_P2.54mm_Vertical",
            62.0, 56.0, 9, 15.24, u1_nets, silk_pad=2.8
        )

        u2_nets = [""] * 40
        u2_nets[0] = "GPS_TX_GP0"   # Pin 1: GP0
        u2_nets[1] = "GPS_RX_GP1"   # Pin 2: GP1
        u2_nets[2] = "GND"          # Pin 3: GND
        u2_nets[3] = "UPS_SDA_GP2"  # Pin 4: GP2
        u2_nets[4] = "UPS_SCL_GP3"  # Pin 5: GP3
        u2_nets[7] = "GND"          # Pin 8: GND
        u2_nets[12] = "GND"         # Pin 13: GND
        u2_nets[17] = "GND"         # Pin 18: GND
        u2_nets[22] = "GND"         # Pin 23: GND
        u2_nets[27] = "GND"         # Pin 28: GND
        u2_nets[32] = "GND"         # Pin 33: GND
        u2_nets[37] = "GND"         # Pin 38: GND
        u2_nets[38] = "VSYS_UPS"    # Pin 39: VSYS
        u2_nets[39] = "VBUS_IN"     # Pin 40: VBUS

        u2 = make_footprint_dual_row(
            "U2", "Pico_40Pin_Stack_UPS_GPS",
            "Connector_PinSocket_2.54mm:PinSocket_2x20_P2.54mm_Vertical",
            95.0, 52.0, 20, 17.78, u2_nets, silk_pad=1.6
        )

        j1 = make_footprint_single_row(
            "J1", "Adafruit_USBC_4090",
            "Connector_PinSocket_2.54mm:PinSocket_1x06_P2.54mm_Vertical",
            62.0, 92.0, ["VBUS_IN", "GND", "", "", "", ""], is_jst=False
        )

        j2 = make_footprint_single_row(
            "J2", "Door_Interlock_JST_XH_2P",
            "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical",
            78.0, 92.0, ["VSYS_UPS", "VSYS_MCU"], is_jst=True
        )

        j3 = make_footprint_single_row(
            "J3", "Arcade_Buttons_SW_JST_XH_6P",
            "Connector_JST:JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical",
            135.0, 52.0, ["BTN1_GP4", "BTN2_GP5", "BTN3_GP6", "BTN4_GP7", "BTN5_GP8", "GND"], is_jst=True
        )

        j4 = make_footprint_single_row(
            "J4", "Arcade_Buttons_LED_JST_XH_6P",
            "Connector_JST:JST_XH_B6B-XH-A_1x06_P2.54mm_Vertical",
            135.0, 76.0, ["LED1_GP9", "LED2_GP10", "LED3_GP26", "LED4_GP27", "LED5_GP28", "GND"], is_jst=True
        )

        j5 = make_footprint_single_row(
            "J5", "Piezo_Buzzer_JST_XH_2P",
            "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical",
            135.0, 100.0, ["BUZZER_GP29", "GND"], is_jst=True
        )

        holes = "\n".join([
            make_mounting_hole("H1", bx + 4.5, by + 4.5),
            make_mounting_hole("H2", bx + bw - 4.5, by + 4.5),
            make_mounting_hole("H3", bx + 4.5, by + bh - 4.5),
            make_mounting_hole("H4", bx + bw - 4.5, by + bh - 4.5),
        ])

        return f"""(kicad_pcb
      (version 20240108)
      (generator "nature_center_carrier_gen")
      (generator_version "1.0")
      (general
        (thickness 1.6)
        (legacy_teardrops no)
      )
      (paper "A4")
      (layers
        (0 "F.Cu" signal)
        (31 "B.Cu" signal)
        (32 "B.Adhes" user "B.Adhesive")
        (33 "F.Adhes" user "F.Adhesive")
        (34 "B.Paste" user)
        (35 "F.Paste" user)
        (36 "B.SilkS" user "B.Silkscreen")
        (37 "F.SilkS" user "F.Silkscreen")
        (38 "B.Mask" user)
        (39 "F.Mask" user)
        (40 "Dwgs.User" user "User.Drawings")
        (41 "Cmts.User" user "User.Comments")
        (44 "Edge.Cuts" user)
        (46 "B.CrtYd" user "B.Courtyard")
        (47 "F.CrtYd" user "F.Courtyard")
        (48 "B.Fab" user)
        (49 "F.Fab" user)
      )
      (setup
        (pad_to_mask_clearance 0.05)
        (allow_soldermask_bridges_in_footprints no)
      )
    {nets_decl}
    {chr(10).join(edge_lines)}
    {u1}
    {u2}
    {j1}
    {j2}
    {j3}
    {j4}
    {j5}
    {holes}
    )
    """


    def main():
        os.makedirs(PROJECT_DIR, exist_ok=True)
        with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pro"), "w") as f:
            f.write(make_pro())
        with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_sch"), "w") as f:
            f.write(make_sch())
        with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pcb"), "w") as f:
            f.write(make_pcb())
        print(f"Created KiCad project in ./{PROJECT_DIR}/")
        print(f"Open ./{PROJECT_DIR}/{PROJECT_NAME}.kicad_pro in KiCad 10.")


    if __name__ == "__main__":
        main()
    ```
