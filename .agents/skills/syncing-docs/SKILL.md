---
name: syncing-docs
description: Use when completing any change to firmware code, hardware design, pinouts, carrier PCB scripts, build configuration, or test procedures in this repository, before claiming the work is finished.
---

# Syncing Docs

## Overview

In this repository, `docs/` (built by Zensical and deployed via `.github/workflows/docs.yml`) serves both humans and AI agents. **No firmware, hardware, or build-config change is complete until every affected doc, diagram, and agent context file matches the new truth — and whenever any file in `docs/`, `docs/assets/`, or `zensical.toml` changed, `zensical build --clean` passes.**

Violating the letter of this rule is violating the spirit of this rule.

## Change → Docs Impact Matrix

Check every row that matches files or design decisions you touched:

| What Changed | Files to Inspect & Update |
| :--- | :--- |
| **Pin assignments / peripherals** (`GP*`, `UART0`, `I2C1`, `PIO0`/`PIO1`, `DMA`, `PWM`) | `docs/hardware/pinout.md`, `docs/assets/RP2350-USB-A-wiring-diagram.svg`, `docs/index.md` (Mermaid), `docs/hardware/carrier-pcb.md` (netlist + embedded script), `docs/assets/carrier-pcb-layout.svg`, `docs/agents/llms.txt` |
| **Carrier PCB / power / connectors / BOM** (embedded `generate_kicad_project.py` in `docs/hardware/carrier-pcb.md`, or standalone copy if extracted; `J1–J5`, `U1–U2`, `H1–H4`, interlock, dimensions) | `docs/hardware/architecture.md`, `docs/hardware/carrier-pcb.md`, `docs/assets/carrier-pcb-layout.svg`, `docs/index.md` (Mermaid), `docs/agents/index.md`, `docs/agents/llms.txt`, `docs/roadmap.md` |
| **Firmware behavior / state machine / LED codes / retries** (`usb_msc_test/main.c`, `diskio.c`) | `docs/firmware/architecture.md` (Mermaid state diagram + LED table), `docs/testing/qualification-plan.md`, `docs/agents/index.md`, `docs/agents/llms.txt`, `docs/roadmap.md`; **if `.elf`/`.uf2` was rebuilt, also apply the Build outputs row** |
| **TinyUSB / FatFS / CMake / SDK config** (`CMakeLists.txt`, `tusb_config.h`, `ffconf.h`) | `docs/firmware/architecture.md`, `docs/firmware/usb-msc-fixes.md` (if HCD/clock/stdio changes), `docs/agents/index.md`, `docs/agents/llms.txt`, `docs/roadmap.md`; **if `.elf`/`.uf2` was rebuilt, also apply the Build outputs row** |
| **CSV schema / log filename / test results** | `docs/index.md`, `docs/testing/qualification-plan.md`, `docs/agents/llms.txt`, `docs/roadmap.md` |
| **Build outputs / binary metrics / flashing workflow** | `docs/firmware/build-and-flash.md`, `docs/agents/index.md`, `docs/agents/llms.txt`, `docs/index.md` (status row & `.uf2` size) |
| **New or renamed doc pages** | `zensical.toml` (`nav`), `docs/index.md` (Documentation Map), `docs/agents/llms.txt` (Docs Index) |
| **Milestone completed or added** | `docs/roadmap.md`, `docs/index.md` (Project Status table) |

## Sync Procedure

1. **List what changed** — review `git status` and `git diff` **plus** the list of files edited in this session (critical if files are untracked/uncommitted). Match every item against the matrix above.
2. **Update every affected doc faithfully** — distinguish *verified in build* from *verified on hardware*. Refresh every stale value that already appears in a doc (`text`, `bss`, `.uf2` size, `FF_CODE_PAGE`, blink intervals, pin counts, dates) without bloating compact summaries with unrelated micro-details.
   - If you edited any `docs/assets/*.svg` or Mermaid diagram, keep pin names, net names, and board dimensions consistent with the code/script truth.
   - Always update `docs/agents/llms.txt` whenever any fact it states changes (it is a compact mirror, not optional).
   - Check off **only** the exact sub-items completed in `docs/roadmap.md`; do not mark a bundled checkbox `[x]` when only part of it is done.
3. **Run verification gates** (whenever any file in `docs/`, `docs/assets/`, or `zensical.toml` was modified, mirroring `.github/workflows/docs.yml`):
   ```bash
   # Use .venv/bin/zensical if uv isn't active
   uv run zensical build --clean
   ```
   If any SVG under `docs/assets/` was modified, validate XML syntax **and** double-check coordinates/bounding boxes against neighboring elements so resized shapes or labels do not overlap:
   ```bash
   python3 -c "import glob, xml.etree.ElementTree as ET; [ET.parse(p) for p in glob.glob('docs/assets/*.svg')]; print('SVGs valid')"
   ```
4. **Report what was synced** — in your final response, list the exact `docs/` files updated and the build check result (or explicitly state why zero doc files needed changes).

## Common Rationalizations

| Excuse | Reality |
| :--- | :--- |
| "It's just a tiny constant / one-line fix." | Stale blink rates, pin numbers, and `FF_CODE_PAGE` values mislead future agents and bench testers. Update the line — it takes seconds. |
| "The user seems in a hurry; I'll skip docs." | Drifted hardware/firmware docs waste far more time on the next session or PCB spin than a targeted 30-second sync. |
| "I updated the main markdown page; `llms.txt` can wait." | AI agents often load `docs/agents/llms.txt` instead of the full site. Out-of-sync `llms.txt` silently poisons future agent runs. |
| "I edited docs, skipping `zensical build --clean` is fine." | `.github/workflows/docs.yml` runs `zensical build --clean`; run it locally to catch broken syntax/nav before push. |
| "The SVG diagram is close enough." | Wrong pin labels, pin counts, or dimensions on `RP2350-USB-A-wiring-diagram.svg` or `carrier-pcb-layout.svg` cause wiring mistakes. |

## Red Flags — STOP and Sync First

- About to say "Done!", "Fixed!", or "Ready to flash!" without checking the matrix above.
- Firmware `.elf`/`.uf2` rebuilt with changed size or behavior, while `docs/index.md` / `docs/agents/index.md` / `docs/agents/llms.txt` still quote old numbers.
- Changed a pin, config macro, or filename without checking `docs/agents/llms.txt` and `docs/hardware/` / `docs/firmware/`.
- Edited a file in `docs/` or `docs/assets/` without running `zensical build --clean`.
- Marked a broad `docs/roadmap.md` checkbox `[x]` when only part of it was implemented.
