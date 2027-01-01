---
icon: lucide/clipboard-check
---

# Qualification & Test Plan

## Target CSV Log Schema

Each visitor button press appends one CSV row to the FAT32 USB-A flash drive:

```text
utc_date,utc_time,latitude,longitude,fix_status,sentences,uptime_ms
```

| Column | Description |
| :--- | :--- |
| `utc_date` | UTC date from GPS NMEA `RMC` (empty or sentinel if no fix yet). |
| `utc_time` | UTC time from GPS NMEA `RMC`/`GGA`. |
| `latitude` | Parsed latitude (decimal degrees). |
| `longitude` | Parsed longitude (decimal degrees). |
| `fix_status` | GPS fix validity indicator (e.g., `A`/`V` or fix quality). |
| `sentences` | Cumulative NMEA sentences parsed (proves GPS link liveness even indoors). |
| `uptime_ms` | Monotonic milliseconds since boot. |

## Phase 1: `hello.txt` MSC Bench Test (Immediate Next Gate)

Using `source/usb_msc_test/build/usb_msc_test.uf2`:

- [ ] Flash `usb_msc_test.uf2` via ChromeOS Files drag-and-drop to `RP2350`.
- [ ] Insert a FAT32-formatted USB-A flash drive into the RP2350-USB-A port (`GP12`/`GP13`).
- [ ] Power-cycle (cold boot) and observe `GP16` WS2812:
  - [ ] Starts with **blue blink** (`500 ms`) while `GP28` alternates opposite `GP16`
  - [ ] Pulses **amber** briefly on each 3-second write, then plays a non-repeating audio preset on `GP29`
  - [ ] Blinks **green** (`500 ms`) between writes
- [ ] Power off via door/VSYS switch, remove the flash drive, and mount it on a desktop computer.
- [ ] Verify:
  - [ ] No filesystem dirty bit / repair warning on desktop mount.
  - [ ] `TESTLOG.CSV` exists with header `seq,audio,utc_date,utc_time,latitude,longitude,fix_status,fix_quality,sats,sentences,uptime_ms,ups_ok,ups_v,ups_ma,ups_mw,ups_pct,err_count,last_err` and valid incrementing rows (with `sentences > 0` when GPS is attached, valid UTC date/time/lat/lon once fixed, and `ups_ok=1` with voltage/current/power/SoC when `Pico-UPS-B` is attached or `ups_ok=0` with blank UPS columns otherwise).
  - [ ] `UPSDIAG.CSV` exists with header `seq,utc_date,utc_time,uptime_ms,ups_ok,step,ret,detail,err_count,sda_idle,scl_idle,sda_post,scl_post,scan_count,scan_addrs,scan_timeout,bus_mv,current_ma,overflow` matching each `seq` timestamp.
- [ ] Repeat once with the drive **already plugged in at cold boot**, and once **hot-plugged after boot**.

## Phase 2: 4-Step Thumb-Drive Qualification Plan

Run this qualification matrix against the exact flash-drive brand/model chosen for the three field enclosures:

| Step | Test Case | Pass Criteria |
| :---: | :--- | :--- |
| **1** | **Cold Boot Enumeration** | Drive enumerates reliably across repeated power-on cycles (including through `Pico-UPS-B` + door interlock switch). |
| **2** | **50–100 `f_sync()` CSV Appends** | All 50–100 rows are present, well-formed, in order, with zero dropped or corrupted lines and clean desktop mount afterward. |
| **3** | **Power-Pull Swaps** | Pulling power / opening the door interlock between writes (and swapping drives) leaves existing CSV data intact and cleanly resumes logging on the replacement drive. *(Note: in normal field use, opening the enclosure door cuts `VSYS_MCU` and forces a cold boot — volunteers do **not** hot-swap drives while powered.)* |
| **4** | **Bounded RAM Ring-Buffer Drain** | *Bench hot-unplug / busy-drive test only:* button presses recorded while the USB drive is absent, busy, or unmounted (with `VSYS_MCU` still powered) queue in a bounded RAM ring buffer and flush in order once a drive mounts. *(Does not persist across a door-open `VSYS_MCU` power cut.)* |

## Troubleshooting Quick Reference

| Observation | Likely Cause | Check |
| :--- | :--- | :--- |
| **Stuck blue blink** | Drive not enumerating | Confirm FAT32 format & 512-byte sectors, verify 5 V USB-A VBUS under load, test a lower-current/older USB 2.0 flash drive, verify `GP12`/`GP13` (`PIO_USB_PINOUT_DPDM`). |
| **Red fast blink (`150 ms`)** | `tuh_init(1)` or FatFS failure | Confirm exFAT/NTFS wasn't used (FatFS is configured with `FF_FS_EXFAT=0`), check MBR/FAT32 partition, temporarily enable UART debug on a non-GPS pin to inspect the `FRESULT` code. |
| **Stuck amber solid** | Block I/O hanging | Should automatically break out after `5000 ms` (`MSC_IO_TIMEOUT_MS`); if not, check power brownout on `VSYS_MCU`. |
| **No LED activity** | Clock/power/flash issue | Confirm `RP2350` boots the new `.uf2` (not still in bootloader) and `VSYS_MCU` is present with the door interlock closed. |
