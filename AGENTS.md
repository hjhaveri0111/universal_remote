# AGENTS.md

Context for coding agents working in this repository. Keep this file and all files in `docs/` accurate when behavior, structure, wiring, commands, or decisions change. Do not leave stale architecture/status notes.

## Source of truth
- `universal_remote_spec.md` — engineering spec and architecture rules (read first for non-trivial work).
- `docs/PROJECT_CONTEXT.md` — current codebase map, runtime flow, and implemented-vs-planned boundaries.
- `docs/HARDWARE_CONTEXT.md` — hardware, pins, known device codes, and local dev commands.
- `docs/BEST_PRACTICES.md` — researched best practices for ESP32 universal-remote features (IR TX/RX/learning, ESP-NOW, architecture/testing). Follow this for implementation choices unless there is a documented project-specific reason to deviate.
- `docs/TRACKER.md` — implementation progress tracker; update status when work lands.

## Project
ESP-IDF (v6.1.1) + C++ universal remote on ESP32-WROOM-32 (ELEGOO ESP32 dev board). Local web UI -> command handling -> transport/sink (target) -> device. Current verified vertical slice: Web UI `Volume Up` for Yamaha RX-V867 (`Receiver`) transmits IR and the receiver responds.

## Non-negotiable rules
- Preserve modularity: sources express intent; Activity Manager orchestrates activities; Command Manager validates/dispatches individual device commands; sinks translate logical commands to transport ops; drivers handle hardware/protocol I/O details.
- Command sources must not contain transport/device protocol details. Command Manager must not contain IR/Bluetooth/Wi-Fi protocol or hardware details. Activities must submit device commands through Command Manager (never call sinks/drivers directly).
- Do not represent activities as `DeviceCommand`s. Do not conflate command accepted / dispatched / transmitted / device-confirmed.
- Preserve the working Yamaha Volume Up path during refactors.
- Make incremental, reviewable changes. Inspect actual interfaces before editing; do not assume illustrative spec code exists.
- Do not invent hardware capabilities, protocol codes, test results, or answers to open decisions in `universal_remote_spec.md` §14.

## Working conventions
- Build before/after meaningful changes: `source ~/.espressif/v6.1.1/esp-idf/export.sh && idf.py build`
- Flash/monitor (when hardware attached): `idf.py -p /dev/cu.usbserial-0001 flash monitor` (`Ctrl+]` exits monitor)
- Prefer targeted patches. Keep ESP-IDF component boundaries/CMake `REQUIRES` aligned with real dependencies.
- Secrets are gitignored (`main/wifi_secrets.h`, `components/wifi_manager/wifi_credentials.h`); never commit credentials.
- When changing APIs, command names/IDs, routes, component ownership, or hardware mappings, update the relevant `docs/` file(s) and `docs/TRACKER.md` in the same change.
