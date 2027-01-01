# Project Context (for agents)

Current implementation snapshot. Update this file when components, interfaces, routes, command flow, or implementation status changes.

## Layout
- `main/main.cpp` — app entry; inits IR transmitter, registers IR command sink, inits Wi-Fi; registers handler for `REMOTE_WIFI_READY` to start web server; after connect it delays 2s and dispatches Yamaha `VolumeUp` through Command Manager as a temporary hardware test.
- `components/wifi_manager/` — STA Wi-Fi init/connect, posts `REMOTE_WIFI_EVENTS` / `REMOTE_WIFI_READY` on IP acquisition. Credentials from `components/wifi_manager/wifi_credentials.h` (gitignored).
- `components/web_server/` — `esp_http_server`, serves embedded `www/index.html|style.css|app.js`.
  - `GET /` `/style.css` `/app.js`
  - `GET /api/devices` -> JSON array from device_manager (`[{id,name}]`; `type` exists in model but is not serialized).
  - `POST /api/commands` body `{"deviceId":<int>,"command":"<name>"}` -> parses command name, builds `CommandRequest{source=WebServer,...}`, dispatches via `command_manager_execute`.
  - Success response: `202 {"accepted":true,"status":"transmitted"|"dispatched"}` (IR path reports `transmitted` after `rmt_tx_wait_all_done` succeeds; this is not device-confirmed).
  - Errors: `400` bad request/unknown command, `404` unknown device, `422` command not supported by device, `501` command supported but no sink/mapping for device, `500` execution failure.
- `components/device_manager/` — static device table (`Television`/`Receiver`/`SetTopBox`), IDs are enum ordinal values (0/1/2) used by API/UI.
- `components/command_dispatch/` — shared command contract: `CommandSource`, `DeviceCommand`, `CommandRequest`, `CommandResultStatus`, `ICommandSink`, and minimal device->sink registry/resolver. No protocol/hardware details.
- `components/command_manager/` — parses command names, checks per-device support matrix, resolves sink via registry, dispatches request. No IR/Bluetooth/Wi-Fi protocol or hardware details.
- `components/ir_command_sink/` — `IrCommandSink` implements `ICommandSink`; registers for `Receiver`; maps `Receiver + VolumeUp` to `ir_transmitter_send_volume_up()` and reports `transmitted` on success.
- `components/ir_transmitter/` — ESP-IDF RMT TX on GPIO21, 38kHz carrier. Exposes generic `ir_transmitter_send_nec(uint32_t)` plus pure `ir_transmitter_build_nec_frame()` for NEC frame construction; `ir_transmitter_send_volume_up()` is a thin wrapper over the Yamaha Volume Up code (`0xE51A857A`) to preserve the verified path. Waits for TX completion (`rmt_tx_wait_all_done`, 1000ms timeout).
- `components/ir_receiver/` — ESP-IDF RMT RX on GPIO23, logs symbols; init present but `ir_receiver_init()` is commented out in `main.cpp`.

## Actual command flow (today)
Web UI button -> `POST /api/commands` -> `web_server` builds `CommandRequest` (`WebServer`) -> `command_manager_execute` validates support + resolves sink -> `IrCommandSink` (Receiver only) -> `ir_transmitter_send_volume_up()` -> RMT TX.  
Boot path: `app_main` also sends Receiver VolumeUp through Command Manager after Wi-Fi connect delay (temporary test).

## Command/API surface
- Command names: `power_on, power_off, volume_up, volume_down, mute, channel_up, channel_down, navigate_up, navigate_down, navigate_left, navigate_right, select, back`.
- Support matrix is defined in `command_manager_is_supported()` (logical support, not "implemented on hardware"). Hardware implemented: **Receiver VolumeUp only** via `IrCommandSink`.
- Device IDs (wire): `0=Television, 1=Receiver, 2=SetTopBox`.
- `ESP_OK` boundaries (spec §9): `ir_transmitter_send_nec()` (and wrappers) = RMT TX done; `ir_transmitter_init()` = channel ready; `ICommandSink::execute()` = transport operation completed (`CommandResultStatus`); `command_manager_execute()` = validated, sink resolved, sink returned `ESP_OK`. None prove the target device acted.

## Known drift / tech debt
- `IrCommandSink` still contains the Yamaha `Receiver+VolumeUp -> 0xE51A857A` mapping directly (Phase 2 target: device profile/mapping outside sink/driver).
- `DeviceCommand` missing `PowerToggle` (Phase 2).
- Frontend has hardcoded activity buttons that POST device commands sequentially; no backend Activity Manager.
- IR receiver init is commented out in `main.cpp`.
- No automated tests running in CI here; Unity-style tests exist under `components/device_manager/test/`, `components/command_dispatch/test/`, and `components/command_manager/test/` but were not executed in this session.

## When adding behavior
- New device command: update `DeviceCommand`, parser/name map, support matrix/profile, sink mapping, API/frontend as needed, and docs/tracker.
- New IR command: keep code in device profile/IR mapping (target) not driver; preserve full 32-bit code.
- New transport/device: add sink/profile/driver per spec boundaries; do not bypass Command Manager.
