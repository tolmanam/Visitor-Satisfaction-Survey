---
icon: lucide/milestone
---

# Roadmap

## Done

- [x] Select hardware architecture (`RP2350-USB-A` + `Pico-UPS-B` + `Pico-GPS-L76K` + Adafruit PID 6153 panel-mount USB-C + SPDT door interlock + 5× 24 mm arcade buttons + piezo buzzer).
- [x] Standardize off-board harnesses on **JST-XH (2.54 mm)** (`J2–J4`, combining switches + LEDs into a single 12-pin `BTN_LED_12P` socket) and power entry on **JST-PH 6P (2.00 mm)** (`J1`, PID 6153), shrinking the flat non-stacked board to **`100 × 85 mm`** (`v1.9`: fits ≤ `100 × 100 mm` prototype tier, balanced-parens assertion).
- [x] Complete archived Arduino-Pico smoke test (LED alternation, `SoundPreset` sequencer, `Serial1` NMEA `RMC`/`GGA` fix check).
- [x] Bring up `GP16` WS2812 blink on `pio1` with Pico SDK.
- [x] Resolve RP2350 PIO-USB host linker mismatch (`hcd_pio_usb.c`, `PIO_USB_USE_TINYUSB`, `RHPORT_OFFSET=1`, `OPT_MCU_RP2040`, `120 MHz` clock, disabled `stdio_usb`, `diskio.c` timeout guard).
- [x] Generate Zensical documentation site with AI agent guides and Mermaid/SVG diagrams.

## Next (In Order)

1. **Bench-test `hello.txt` MSC firmware**
   - [ ] Flash `source/usb_msc_test/build/usb_msc_test.uf2` and run the [Phase 1 bench test](testing/qualification-plan.md#phase-1-hellotxt-msc-bench-test-immediate-next-gate).
2. **Finalize & fabricate carrier PCB (×3)**
   - [ ] Continuity-check an actual Adafruit PID 6153 cable to confirm `J1` `JST-PH 6P` pin 1–6 wire order (`Red/Black/White/Blue/Green/Yellow`) and verify peak load + UPS charge current stays under JST-PH's ~2 A rating.
   - [ ] Confirm `U2` (`Pico-UPS-B`) and `U3` (`Pico-GPS-L76X`) flat socket net assignments (plus `U2` `board_h` / bottom overhang and whether `4.7 kΩ` `I2C1` pull-ups are needed), verify `U1` silkscreen pin order and USB-A plug depth in the `30.1 mm` lane below `U1`.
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
