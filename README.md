# Nature Center GPS Button Logger

Hardware, firmware, carrier PCB, and testing documentation for three wall-mountable, battery-backed **Visitor Satisfaction Survey** units built with the Waveshare RP2350-USB-A.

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
