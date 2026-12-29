# Nature Center GPS Button Logger

Hardware, firmware, carrier PCB, and testing documentation for three wall-mountable, battery-backed **Visitor Satisfaction Survey** units built with the Waveshare RP2350-USB-A.

## Why This Exists

A nature center manager needed a simple way to collect visitor feedback across three sites without paying costly recurring fees for commercial hardware. We skipped connected platforms like ESP32 (Wi-Fi/Bluetooth) because managed county networks and non-IT staffing make networked devices brittle over time. Instead, each unit runs completely offline, uses GPS for accurate timestamps and zero-configuration site identification across the three locations, and logs a plain CSV to a removable USB thumb drive that staff can pull easily. See [Background & Design Rationale](docs/index.md#background-design-rationale) for details.

## Repository Layout

| Path | Purpose |
| :--- | :--- |
| [`src/`](src/) | Python source & tooling (including [`src/nature_center/generate_kicad_project.py`](src/nature_center/generate_kicad_project.py)) |
| [`source/`](source/) | Microcontroller firmware & hardware tests ([`usb_msc_test/`](source/usb_msc_test/), [`burn-in-test/`](source/burn-in-test/)) |
| [`nature_center_carrier/`](nature_center_carrier/) | Generated KiCad 8/9/10 carrier PCB project (`v1.7.1`, `145 × 88 mm` flat layout) |
| [`docs/`](docs/) | Zensical documentation site & official hardware PDFs (`docs/assets/`) |

## Documentation

Read the full documentation on GitHub Pages:

**[https://tolmanam.github.io/Visitor-Satisfaction-Survey/](https://tolmanam.github.io/Visitor-Satisfaction-Survey/)**

### Quick Links

- **Overview:** [docs/index.md](docs/index.md)
- **Hardware & Carrier PCB:** [docs/hardware/architecture.md](docs/hardware/architecture.md) · [Pinout](docs/hardware/pinout.md) · [KiCad Carrier PCB](docs/hardware/carrier-pcb.md)
- **Firmware:** [docs/firmware/architecture.md](docs/firmware/architecture.md) · [Build & Flash](docs/firmware/build-and-flash.md)
- **Testing & Roadmap:** [Qualification Plan](docs/testing/qualification-plan.md) · [Roadmap](docs/roadmap.md)
- **For AI Agents:** [Agent Guide](docs/agents/index.md) · [Compact Context (`llms.txt`)](docs/agents/llms.txt)

## Local Docs Preview

```bash
uv run zensical serve
```

Static site builds run automatically via [`.github/workflows/docs.yml`](.github/workflows/docs.yml) using `zensical build --clean` and publish to GitHub Pages on pushes to `main` (or manual `workflow_dispatch`).
