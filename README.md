# NightPager TC002

NightPager is a minimal bedside notification application for the Ulanzi TC002.

## Hardware

- Ulanzi TC002
- 52x16 RGB LED matrix
- Z21 / ARMv7 Cortex-A7
- Linux / FlyThings runtime
- Speaker
- Rotary knob/buttons
- Wi-Fi
- Device IP during development: configured locally, never hardcoded

## Goal

Idle:
- Display completely black
- Wi-Fi remains active

Alert:
- Receive local HTTP POST
- Display caller/message
- Play a short local sound
- Return to black after a configurable delay

Later:
- Local alarm clock
- Physical acknowledgement using knob/button

## Security

- LAN only
- No cloud dependency
- No arbitrary remote downloads
- No shell exposed by NightPager
- HTTP authentication token
- Never write persistent firmware during development

## Development constraints

- C++11
- Target: ARMv7 / Z21
- FlyThings / EasyUI
- Build on macOS ARM64 using Docker
- Output: `dist/libzkgui.so`, `dist/ui/main.ftu`, `dist/ui/audio/ding.mp3`, `dist/EasyUI.cfg`
- Deploy to TC002 tmpfs only (`/tmp/libzkgui.so`, `/tmp/ui/`, `/tmp/EasyUI.cfg`)
- Never write /res, MTD partitions or update.img
- Power cycle must restore the official Ulanzi application