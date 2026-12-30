#!/usr/bin/env python3
"""
Generates a complete KiCad 8/9/10 project (nature_center_carrier) for the
Nature Center GPS Button-Logging Carrier Board:
  - U1: Waveshare RP2350-USB-A (17.50mm x 33.00mm, 2x 1x09 2.54mm sockets, 15.24mm row spacing)
  - U2: Pico-UPS-B socket (21.00mm x 51.00mm, 2x 1x20 2.54mm sockets, 17.78mm row spacing)
  - U3: Pico-GPS-L76X socket (21.00mm x 55.95mm, 2x 1x20 2.54mm sockets, 17.78mm row spacing)
  - J1: Adafruit PID 6153 USB-C screw panel mount -> 6-pin JST-PH 2.00mm (internal 5.1k CC pulldowns; VBUS_IN + GND only)
  - J2-J4: Bottom-edge JST-XH 2.54mm bank (DOOR_VSYS_2P, combined BTN_LED_12P, BUZZER_2P) with strain-relief margin
  - H1-H4: 4x M3 Mounting Holes
  - Board Outline: 100.00mm x 85.00mm (origin 50, 40)
"""

import os
import uuid

PROJECT_DIR = "nature_center_carrier"
PROJECT_NAME = "nature_center_carrier"

RP2350_ROW_SPACING = 15.24
PICO40_ROW_SPACING = 17.78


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
        ("U1: Waveshare RP2350-USB-A (17.5x33mm, 2x 1x09 Socket)", 30, 30, [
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
            ("15: GP3 (UPS_SCL -> U2.10)", "UPS_SCL_GP3"),
            ("16: GP2 (UPS_SDA -> U2.9)", "UPS_SDA_GP2"),
            ("17: GP1 (GPS_RX -> U3.2)", "GPS_RX_GP1"),
            ("18: GP0 (GPS_TX -> U3.1)", "GPS_TX_GP0"),
        ]),
        ("U2: Pico-UPS-B Socket (Flat 40-Pin)", 125, 30, [
            ("Pin 9: HAT GP6 (INA219 SDA)", "UPS_SDA_GP2"),
            ("Pin 10: HAT GP7 (INA219 SCL)", "UPS_SCL_GP3"),
            ("Pin 36: 3V3", "+3V3"),
            ("Pin 38: GND", "GND"),
            ("Pin 39: VSYS", "VSYS_UPS"),
            ("Pin 40: VBUS", "VBUS_IN"),
        ]),
        ("U3: Pico-GPS-L76X Socket (Flat 40-Pin)", 125, 70, [
            ("Pin 1: GP0 (UART0_TX)", "GPS_TX_GP0"),
            ("Pin 2: GP1 (UART0_RX)", "GPS_RX_GP1"),
            ("Pin 38: GND", "GND"),
            ("Pin 39: VSYS", "VSYS_UPS"),
            ("Pin 40: VBUS", "VBUS_IN"),
        ]),
        ("J1: Adafruit PID 6153 USB-C Panel Mount (1x06 JST-PH 2.0mm)", 125, 105, [
            ("1: VBUS (Red)", "VBUS_IN"),
            ("2: GND (Black)", "GND"),
            ("3-6: D-/D+/CC1/CC2 (NC; internal 5.1k Rd)", ""),
        ]),
        ("J2: Door Interlock Switch (1x02 JST-XH)", 125, 130, [
            ("1: COM (VSYS from UPS)", "VSYS_UPS"),
            ("2: NO (Switched 5V to MCU)", "VSYS_MCU"),
        ]),
        ("J3: 5x Illuminated Arcade Buttons (1x12 JST-XH)", 225, 30, [
            ("1: BTN1_NO", "BTN1_GP4"),
            ("2: BTN2_NO", "BTN2_GP5"),
            ("3: BTN3_NO", "BTN3_GP6"),
            ("4: BTN4_NO", "BTN4_GP7"),
            ("5: BTN5_NO", "BTN5_GP8"),
            ("6: SW_COM_GND", "GND"),
            ("7: LED1+", "LED1_GP9"),
            ("8: LED2+", "LED2_GP10"),
            ("9: LED3+", "LED3_GP26"),
            ("10: LED4+", "LED4_GP27"),
            ("11: LED5+", "LED5_GP28"),
            ("12: LED_GND", "GND"),
        ]),
        ("J4: Passive Piezo Buzzer (1x02 JST-XH)", 225, 95, [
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
  (generator_version "1.9")
  (uuid "{uid()}")
  (paper "A4")
  (title_block
    (title "Nature Center GPS Button-Logging Carrier PCB")
    (date "2026-12-30")
    (rev "1.9")
    (comment 1 "Compact 100x85mm flat layout: PID 6153 JST-PH + combined BTN_LED_12P")
  )
{body}
)
"""


def pad_thru(num, x, y, net_name, drill=1.0, size=1.65, shape="oval"):
    net_id = NET_MAP.get(net_name, 0)
    if num == "1" and shape == "oval":
        shape = "rect"
    return f"""    (pad "{num}" thru_hole {shape} (at {x:.3f} {y:.3f}) (size {size:.2f} {size:.2f}) (drill {drill:.2f})
      (layers "*.Cu" "*.Mask")
      (net {net_id} "{net_name}")
      (uuid "{uid()}")
    )"""


def fp_rect(x1, y1, x2, y2, layer="F.SilkS", width=0.15):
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


def make_footprint_dual_row(
    ref, val, lib_name, x, y, rows, row_spacing,
    board_w, board_h, pin_nets, top_overhang=None
):
    pads = []
    for i in range(rows):
        pads.append(pad_thru(str(i + 1), 0.0, i * 2.54, pin_nets[i]))
    for i in range(rows):
        pads.append(pad_thru(str(rows + i + 1), row_spacing, (rows - 1 - i) * 2.54, pin_nets[rows + i]))

    pin_span_h = (rows - 1) * 2.54
    side_margin = (board_w - row_spacing) / 2.0
    if top_overhang is None:
        top_overhang = (board_h - pin_span_h) / 2.0
    bot_overhang = board_h - pin_span_h - top_overhang

    x1 = -side_margin
    x2 = row_spacing + side_margin
    y1 = -top_overhang
    y2 = pin_span_h + bot_overhang

    fab_box = fp_rect(x1, y1, x2, y2, layer="F.Fab", width=0.12)
    silk_box = fp_rect(x1 - 0.15, y1 - 0.15, x2 + 0.15, y2 + 0.15, layer="F.SilkS", width=0.15)
    t_ref = fp_text("reference", ref, row_spacing / 2.0, y1 - 2.0)
    t_val = fp_text("value", val, row_spacing / 2.0, y2 + 2.2, "F.Fab")

    return f"""  (footprint "{lib_name}" (layer "F.Cu")
    (at {x:.3f} {y:.3f})
    (uuid "{uid()}")
{t_ref}
{t_val}
{fab_box}
{silk_box}
{chr(10).join(pads)}
  )"""


def make_footprint_single_row(ref, val, lib_name, x, y, pin_nets, is_jst=True, angle=0.0):
    pads = []
    for i, net in enumerate(pin_nets):
        pads.append(pad_thru(str(i + 1), 0.0, i * 2.54, net))

    h = (len(pin_nets) - 1) * 2.54
    if is_jst:
        outline = fp_rect(-2.45, -2.45, 3.30, h + 2.45)
    else:
        outline = fp_rect(-1.40, -1.40, 1.40, h + 1.40)

    t_ref = fp_text("reference", ref, 0.5, -4.0)
    t_val = fp_text("value", val, 0.5, h + 4.0, "F.Fab")
    rot_clause = f" {angle:.1f}" if angle else ""

    return f"""  (footprint "{lib_name}" (layer "F.Cu")
    (at {x:.3f} {y:.3f}{rot_clause})
    (uuid "{uid()}")
{t_ref}
{t_val}
{outline}
{chr(10).join(pads)}
  )"""


def make_footprint_jst_ph(ref, val, lib_name, x, y, pin_nets, angle=0.0):
    """Vertical JST-PH 2.00mm shrouded header (used for J1 PID 6153 power entry)."""
    pads = [pad_thru(str(i + 1), 0.0, i * 2.00, net, drill=0.75, size=1.35) for i, net in enumerate(pin_nets)]
    h = (len(pin_nets) - 1) * 2.00

    body_x1, body_x2 = -1.70, 2.80
    body_y1, body_y2 = -1.95, h + 1.95
    fab_box = fp_rect(body_x1, body_y1, body_x2, body_y2, layer="F.Fab", width=0.12)
    silk_box = fp_rect(body_x1 - 0.15, body_y1 - 0.15, body_x2 + 0.15, body_y2 + 0.15, layer="F.SilkS", width=0.15)

    t_ref = fp_text("reference", ref, 0.55, -3.5)
    t_val = fp_text("value", val, 0.55, h + 3.5, "F.SilkS")
    rot_clause = f" {angle:.1f}" if angle else ""

    return f"""  (footprint "{lib_name}" (layer "F.Cu")
    (at {x:.3f} {y:.3f}{rot_clause})
    (uuid "{uid()}")
{t_ref}
{t_val}
{fab_box}
{silk_box}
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

    bx, by, bw, bh = 50.0, 40.0, 100.0, 85.0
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

    sr_y = by + bh - 10.0
    strain_relief = [
        f'  (gr_line (start {bx + 10.0:.2f} {sr_y:.2f}) (end {bx + bw - 10.0:.2f} {sr_y:.2f}) '
        f'(stroke (width 0.15) (type dash)) (layer "Cmts.User") (uuid "{uid()}"))',
        f'  (gr_text "STRAIN RELIEF MARGIN (10mm)" (at {bx + bw / 2.0:.2f} {by + bh - 3.5:.2f} 0) '
        f'(layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.1 1.1))))',
    ]

    u1_nets = [
        "VSYS_MCU", "GND", "+3V3", "BUZZER_GP29", "LED5_GP28",
        "LED4_GP27", "LED3_GP26", "LED2_GP10", "LED1_GP9",
        "BTN5_GP8", "BTN4_GP7", "BTN3_GP6", "BTN2_GP5", "BTN1_GP4",
        "UPS_SCL_GP3", "UPS_SDA_GP2", "GPS_RX_GP1", "GPS_TX_GP0",
    ]
    u1 = make_footprint_dual_row(
        "U1", "Waveshare_RP2350_USB_A",
        "Connector_PinSocket_2.54mm:PinSocket_2x09_P2.54mm_Vertical",
        60.0, 48.0, 9, RP2350_ROW_SPACING,
        board_w=17.50, board_h=33.00, pin_nets=u1_nets, top_overhang=2.88
    )

    u2_nets = [""] * 40
    u2_nets[8] = "UPS_SDA_GP2"
    u2_nets[9] = "UPS_SCL_GP3"
    u2_nets[35] = "+3V3"
    u2_nets[37] = "GND"
    u2_nets[38] = "VSYS_UPS"
    u2_nets[39] = "VBUS_IN"
    u2 = make_footprint_dual_row(
        "U2", "Pico_UPS_B_Socket",
        "Connector_PinSocket_2.54mm:PinSocket_2x20_P2.54mm_Vertical",
        88.0, 49.5, 20, PICO40_ROW_SPACING,
        board_w=21.00, board_h=51.00, pin_nets=u2_nets, top_overhang=4.80
    )

    u3_nets = [""] * 40
    u3_nets[0] = "GPS_TX_GP0"
    u3_nets[1] = "GPS_RX_GP1"
    u3_nets[37] = "GND"
    u3_nets[38] = "VSYS_UPS"
    u3_nets[39] = "VBUS_IN"
    u3 = make_footprint_dual_row(
        "U3", "Pico_GPS_L76X_Socket",
        "Connector_PinSocket_2.54mm:PinSocket_2x20_P2.54mm_Vertical",
        119.0, 50.5, 20, PICO40_ROW_SPACING,
        board_w=21.00, board_h=55.95, pin_nets=u3_nets, top_overhang=5.82
    )

    # Bottom-edge harness bank (all connectors along y = 111.0, rotated 90 deg, 11.55 mm strain-relief margin)
    bank_y = by + bh - 14.0
    # J1: Adafruit PID 6153 USB-C panel mount -> 6-pin JST-PH 2.00mm (internal 5.1k Rd pulldowns)
    # Pin 1=Red(VBUS), 2=Black(GND), 3=White(D-), 4=Blue(D+), 5=Green(CC1), 6=Yellow(CC2)
    j1 = make_footprint_jst_ph(
        "J1", "USBC_IN_PH6",
        "Connector_JST:JST_PH_B6B-PH-K_1x06_P2.00mm_Vertical",
        63.0, bank_y, ["VBUS_IN", "GND", "", "", "", ""], angle=90.0
    )
    j2 = make_footprint_single_row(
        "J2", "DOOR_VSYS_2P",
        "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical",
        83.0, bank_y, ["VSYS_UPS", "VSYS_MCU"], is_jst=True, angle=90.0
    )
    j3 = make_footprint_single_row(
        "J3", "BTN_LED_12P",
        "Connector_JST:JST_XH_B12B-XH-A_1x12_P2.54mm_Vertical",
        96.0, bank_y, [
            "BTN1_GP4", "BTN2_GP5", "BTN3_GP6", "BTN4_GP7", "BTN5_GP8", "GND",
            "LED1_GP9", "LED2_GP10", "LED3_GP26", "LED4_GP27", "LED5_GP28", "GND",
        ],
        is_jst=True, angle=90.0
    )
    j4 = make_footprint_single_row(
        "J4", "BUZZER_2P",
        "Connector_JST:JST_XH_B2B-XH-A_1x02_P2.54mm_Vertical",
        134.0, bank_y, ["BUZZER_GP29", "GND"], is_jst=True, angle=90.0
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
  (generator_version "1.9")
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
{chr(10).join(strain_relief)}
{u1}
{u2}
{u3}
{j1}
{j2}
{j3}
{j4}
{holes}
)
"""


def main():
    os.makedirs(PROJECT_DIR, exist_ok=True)
    pro_text = make_pro()
    sch_text = make_sch()
    pcb_text = make_pcb()

    assert pcb_text.count("(") == pcb_text.count(")"), "Unbalanced parentheses in .kicad_pcb"

    with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pro"), "w") as f:
        f.write(pro_text)
    with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_sch"), "w") as f:
        f.write(sch_text)
    with open(os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pcb"), "w") as f:
        f.write(pcb_text)
    print(f"Updated KiCad project in ./{PROJECT_DIR}/ (v1.9: 100x85mm compact flat layout, J1-J4 bank)")


if __name__ == "__main__":
    main()