---
icon: lucide/milestone
---

# Roadmap

## Done

- [x] Select hardware architecture (`RP2350-USB-A` + `Pico-UPS-B` + `Pico-GPS-L76K` + USB-C 4090 + SPDT door interlock + 5× 24 mm arcade buttons + piezo buzzer).
- [x] Standardize off-board harnesses on **JST-XH (2.54 mm)**, transition carrier PCB to a flat non-stacked `145 × 88 mm` layout (`v1.7.1`: `U1/U2/U3` flat sockets, rotated `J1` PID 4090 with M2 holes, bottom-edge `J2–J5` bank, balanced-parens assertion).
- [x] Complete archived Arduino-Pico smoke test (LED alternation, `SoundPreset` sequencer, `Serial1` NMEA `RMC`/`GGA` fix check).
- [x] Bring up `GP16` WS2812 blink on `pio1` with Pico SDK.
- [x] Resolve RP2350 PIO-USB host linker mismatch (`hcd_pio_usb.c`, `PIO_USB_USE_TINYUSB`, `RHPORT_OFFSET=1`, `OPT_MCU_RP2040`, `120 MHz` clock, disabled `stdio_usb`, `diskio.c` timeout guard).
- [x] Generate Zensical documentation site with AI agent guides and Mermaid/SVG diagrams.

## Next (In Order)

1. **Bench-test `hello.txt` MSC firmware**
   - [ ] Flash `source/usb_msc_test/build/usb_msc_test.uf2` and run the [Phase 1 bench test](testing/qualification-plan.md#phase-1-hellotxt-msc-bench-test-immediate-next-gate).
2. **Finalize & fabricate carrier PCB (×3)**
   - [ ] Verify rotated `J1` (PID 4090, `180°`) M2 holes and courtyard against `H2`/`H4` and the right `Edge.Cuts` border in KiCad PCB Editor / DRC.
   - [ ] Confirm `U2` (`Pico-UPS-B`) and `U3` (`Pico-GPS-L76X`) flat socket net assignments (plus `U2` `board_h` / bottom overhang and whether `4.7 kΩ` `I2C1` pull-ups are needed), verify `U1` silkscreen pin order and `J3`/`J4` keying.
   - [ ] Add `GND` / `VBUS_IN` copper pours, route `Power` netclass, pass ERC/DRC, and order boards.
3. **Port remaining firmware subsystems**
   - [ ] Reconcile `GP26–GP29` pin assignments (`LED3–LED5` on `GP26–GP28`, buzzer PWM on `GP29`).
   - [ ] Add debounced active-LOW button scanner on `GP4–GP8` (`INPUT_PULLUP`) and active-HIGH LED control on `GP9, GP10, GP26–GP28`.
   - [ ] Port non-repeating `SoundPreset` piezo sequencer to `GP29`.
   - [ ] Add `UART0` (`GP0`/`GP1`, `9600` baud) NMEA parser for `RMC`/`GGA` and wire `get_fattime()` to GPS UTC when fix is valid.
   - [ ] Add `I2C1` (`GP2`/`GP3`, `INA219` `0x40`) telemetry reader for `Pico-UPS-B`.
   - [ ] Switch FatFS `FF_CODE_PAGE` from `932` to `437`.
   - [ ] Implement bounded RAM ring buffer + `f_sync()` CSV writer matching `utc_date,utc_time,latitude,longitude,fix_status,sentences,uptime_ms`.
4. **Qualify flash drives & assemble 3 field units**
   - [ ] Bench-test the interior USB-A patch-panel jumper with `FatFs` and verify door-interlock power-down behavior.
   - [ ] Complete the [4-step thumb-drive qualification plan](testing/qualification-plan.md#phase-2-4-step-thumb-drive-qualification-plan).
   - [ ] Assemble, bench-burn, label, and deploy all three wall-mountable enclosures.
