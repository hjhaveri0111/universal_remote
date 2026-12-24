# Project Context (for agents)

Current implementation snapshot. Update this file when components, interfaces, routes, command flow, or implementation status changes.

## Layout
- `main/main.cpp` — app entry; inits IR transmitter, Wi-Fi; registers handler for `REMOTE_WIFI_READY` to start web server; after connect it delays 2s and sends Yamaha Volume Up (temporary hardware test).
- `components/wifi_manager/` — STA Wi-Fi init/connect, posts `REMOTE_WIFI_EVENTS` / `REMOTE_WIFI_READY` on IP acquisition. Credentials from `components/wifi_manager/wifi_credentials.h` (gitignored). `main/wifi_secrets.h` also exists (gitignored); not referenced by current code.
- `components/web_server/` — `esp_http_server`, serves embedded `www/index.html|style.css|app.js`.
  - `GET /` `/style.css` `/app.js`
  - `GET /api/devices` -> JSON array from device_manager (`[{id,name}]`; `type` exists in model but is not serialized).
  - `POST /api/commands` body `{"deviceId":<int>,"command":"<name>"}` -> parses/validates via command_manager; on success currently returns `202 {"accepted":true,"transport":"not_implemented"}` (does not distinguish real transport execution from unimplemented/accepted-only paths; see drift).
- `components/device_manager/` — static device table (`Television`/`Receiver`/`SetTopBox`), IDs are enum ordinal values (0/1/2) used by API/UI.
- `components/command_manager/` — parses command names, checks per-device support matrix, executes. **Current drift from target architecture:** depends directly on `ir_transmitter` and hardcodes only route `Receiver + VolumeUp -> ir_transmitter_send_volume_up()`; other supported-but-unwired commands return `ESP_ERR_NOT_SUPPORTED` after logging. No `CommandRequest`, no `ICommandSink`, no sink registry, no device profiles, no activity manager.
- `components/ir_transmitter/` — ESP-IDF RMT TX on GPIO21, 38kHz carrier, builds NEC frame and sends hardcoded Yamaha Volume Up code (`0xE51A857A`); waits for TX completion (`rmt_tx_wait_all_done`, 1000ms timeout).
- `components/ir_receiver/` — ESP-IDF RMT RX on GPIO23, logs symbols; init present but `ir_receiver_init()` is commented out in `main.cpp`.

## Actual command flow (today)
Web UI button -> `POST /api/commands` -> `web_server` parses JSON -> `command_manager_parse` + `command_manager_execute` -> (only Receiver/VolumeUp) `ir_transmitter_send_volume_up()` -> RMT TX. Response is 202 with `transport":"not_implemented"` even on this executed path.  
Boot path: `app_main` also triggers Volume Up once after Wi-Fi connect delay (temporary test).

## Command/API surface
- Command names: `power_on, power_off, volume_up, volume_down, mute, channel_up, channel_down, navigate_up, navigate_down, navigate_left, navigate_right, select, back`.
- Support matrix is defined in `command_manager_is_supported()` (logical support placeholder, not "implemented on hardware"). Hardware implemented: **Receiver VolumeUp only**.
- Device IDs (wire): `0=Television, 1=Receiver, 2=SetTopBox`.

## Known drift / tech debt
- Web response/status text claims not implemented; contradicts working IR Volume Up path. Align response semantics with spec §9 (accepted/dispatched/transmitted).
- `command_manager` owns transport selection and calls driver directly; violates target sink abstraction (§4/6/11.2). Refactor target: `CommandRequest` + `ICommandSink` + `IrSink` + Yamaha profile + NEC encoder separation.
- `DeviceCommand` missing `PowerToggle` but spec requires it distinct from PowerOn/Off (§3.1/7). Yamaha has captured Power Toggle code; not wired.
- Frontend has hardcoded activity buttons that POST device commands sequentially; no backend Activity Manager, no delays/status/cancellation model.
- IR receiver/transmitter are separate components; no shared NEC protocol/codec component.
- No automated tests running in CI here; `components/device_manager/test/` exists (Unity-style) but not validated in this context.

## When adding behavior
- New device command: update `DeviceCommand`, parser/name map, support matrix/profile, API/frontend as needed, and docs/tracker.
- New IR command: keep code in device profile/IR mapping (target) not driver; preserve full 32-bit code.
- New transport/device: add sink/profile/driver per spec boundaries; do not bypass Command Manager.
