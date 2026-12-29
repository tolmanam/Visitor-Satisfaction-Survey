---
icon: lucide/terminal
---

# Build & Flash Workflow

## Development Host Toolchain

| Component | Version / Path |
| :--- | :--- |
| **OS / Environment** | ChromeOS Crostini Linux container |
| **CMake** | `3.25.1` |
| **Ninja** | `1.11.1` |
| **Compiler** | `arm-none-eabi-gcc` `12.2.1` |
| **Pico SDK** | `PICO_SDK_PATH=/home/amtolma/opt/pico/pico-sdk` (TinyUSB `0.18.0`) |
| **Project Directory** | `/home/amtolma/sandbox/nature-center/source/usb_msc_test` |
| **Build Directory** | `/home/amtolma/sandbox/nature-center/source/usb_msc_test/build` |

## Building the Firmware

Run an incremental build from anywhere:

```bash
cmake --build /home/amtolma/sandbox/nature-center/source/usb_msc_test/build
```

!!! note "CMake cache path already matches `source/usb_msc_test/`"
    `source/usb_msc_test/build/CMakeCache.txt` is configured for `/home/amtolma/sandbox/nature-center/source/usb_msc_test` and built cleanly on Dec 29, 2026 (`112 KB` `.uf2`). Only run the clean reconfigure below if you move the folder again or change `PICO_SDK_PATH` / toolchain versions.

For a clean reconfigure (needed if the folder moves or `PICO_SDK_PATH` / toolchain changes):

```bash
rm -rf /home/amtolma/sandbox/nature-center/source/usb_msc_test/build
cmake -S /home/amtolma/sandbox/nature-center/source/usb_msc_test \
      -B /home/amtolma/sandbox/nature-center/source/usb_msc_test/build \
      -G Ninja \
      -DPICO_BOARD=pico2 \
      -DPICO_PLATFORM=rp2350-arm-s
cmake --build /home/amtolma/sandbox/nature-center/source/usb_msc_test/build
```

### Expected Output & Quick Verification

Last verified build (Dec 29, 2026):

```text
   text    data     bss     dec     hex filename
  61024       0   11032   72056   11978 usb_msc_test.elf
```

```bash
arm-none-eabi-size /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.elf
ls -lh /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.uf2
```

To confirm TinyUSB linked the PIO-USB host controller (and **not** the native RP2040/RP2350 HCD):

```bash
# Should print 0 (hcd_rp2040.c compiled out cleanly)
arm-none-eabi-nm /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/CMakeFiles/usb_msc_test.dir/home/amtolma/opt/pico/pico-sdk/lib/tinyusb/src/portable/raspberrypi/rp2040/hcd_rp2040.c.o | wc -l

# Should print strong 'T' symbols for hcd_configure, hcd_init, pio_usb_host_irq_handler
arm-none-eabi-nm /home/amtolma/sandbox/nature-center/source/usb_msc_test/build/usb_msc_test.elf | grep -E " (hcd_init|hcd_configure|pio_usb_host_irq_handler)$"
```

## Flashing on ChromeOS Crostini

!!! warning "Known Crostini Flashing Constraints"
    - Direct `mount /dev/sda1` inside Crostini fails with `permission denied`.
    - The CMake-built `picotool` v2.3.1 lacks USB support (`PICOTOOL_NO_LIBUSB`).
    - **Use ChromeOS Files UF2 drag-and-drop instead.**

1. Hold **BOOTSEL** on the Waveshare RP2350-USB-A while plugging its USB-C port into the Chromebook (or double-tap reset if configured).
2. Confirm the **`RP2350`** removable drive appears in **ChromeOS Files**.
3. Copy/drag `source/usb_msc_test/build/usb_msc_test.uf2` onto the `RP2350` drive.
4. The board reboots automatically and begins running firmware (`GP16` WS2812 starts blinking blue while waiting for a flash drive).

## Building This Documentation Site

```bash
# Local live preview
uv run zensical serve

# Production static build
uv run zensical build --clean
```
