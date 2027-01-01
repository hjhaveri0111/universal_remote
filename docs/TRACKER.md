# Implementation Tracker

Tracks implementation progress against `universal_remote_spec.md`. Update this file in the same change when a task is started/completed, behavior is verified, or scope/decisions change. Keep entries factual (no session notes). Use `[x]` done, `[~]` partial/in-progress, `[ ]` not started, `[!]` blocked/needs decision.

## Update rules (for agents)
- Mark `[x]` only when the code path exists and the acceptance condition is met; note "verified on hardware" only when actually verified.
- If a refactor preserves behavior, keep the behavior item checked and update notes.
- Add new rows for discovered work; keep them under the right phase.
- Record open decisions by linking to spec §14; do not invent answers here.

## Current verified baseline
- [x] End-to-end Yamaha RX-V867 Volume Up: Web UI -> `/api/commands` -> `command_manager_execute` -> `IrCommandSink` -> `ir_transmitter_send_volume_up()` -> physical receiver responds (verified on hardware, including after Phase 1 refactor).

## Phase 0 — Foundation (completed)
- [x] ESP-IDF 6.1.1 project builds (`idf.py build`).
- [x] Wi-Fi STA connect + IP event (`wifi_manager`), credentials via gitignored header.
- [x] Local web server + embedded frontend (`/`, `/style.css`, `/app.js`, `/api/devices`, `POST /api/commands`).
- [x] Device Manager static registry (TV/Receiver/SetTopBox IDs 0/1/2) + JSON endpoint.
- [x] Command Manager parse/support-check/execute skeleton.
- [x] IR receiver RMT RX on GPIO23 (component implemented; init commented out in `main.cpp`).
- [x] IR transmitter RMT TX on GPIO21, NEC frame, Yamaha Volume Up code `0xE51A857A`.
- [x] Temporary boot-time Volume Up send in `main.cpp` (test aid; remove when no longer needed).

## Phase 1 — Command abstraction and IR sink (spec §12)
Acceptance: Web UI Volume Up still controls Yamaha; Command Manager has no IR protocol/hardware details; sink selection abstracted.
- [x] Inspect current interfaces/dependencies (do before refactor).
- [x] Introduce `CommandSource` + `CommandRequest` (typed request model).
- [x] Introduce `ICommandSink` interface.
- [x] Implement minimal sink registry/resolver (device/transport config driven as appropriate).
- [x] Implement `IrSink` (`IrCommandSink`).
- [x] Move Yamaha Volume Up dispatch behind `IrSink`.
- [x] Remove direct `ir_transmitter` dependency from Command Manager.
- [x] Preserve/verify web UI Volume Up path after refactor (build passes; verified on hardware).
- [x] Align web API response semantics with spec §9 (accepted/dispatched/transmitted; IR success reports `transmitted`, not device-confirmed).

## Phase 2 — IR profiles and additional commands (spec §12)
Acceptance: Volume Up/Down/Power Toggle work through same IR sink + protocol path; device codes outside driver/Command Manager.
- [~] Extract reusable NEC encoder from hardware driver. (Generic `ir_transmitter_send_nec()` + pure/testable `ir_transmitter_build_nec_frame()` added; Yamaha Volume Up wrapper preserved. Full encoder/profile extraction still pending.)
- [ ] Create Yamaha RX-V867 device profile/mapping.
- [ ] Add `PowerToggle` to command model (distinct from PowerOn/Off); parse/name/UI support as needed.
- [ ] Wire Yamaha Volume Down (`0xC8370D7A`) through app pipeline.
- [ ] Wire Yamaha Power Toggle (`0xD52A817E`) through app pipeline.
- [ ] Test each command independently on hardware.

## Phase 3 — Device support
- [ ] Identify Television model and command set (open decision).
- [ ] Establish/verify television command mappings.
- [ ] Add television profile + IR codes.
- [ ] Investigate MAG555 wireless protocol (do not assume Bluetooth).
- [ ] Implement MAG555 transport/sink only after verification.
- [ ] Define device input-selection model (spec §14).

## Phase 4 — Physical input
- [ ] Implement Button Manager (GPIO/input details TBD).
- [ ] Convert button presses into `CommandRequest`s routed through Command Manager.
- [ ] Verify web and physical input share same device-command pipeline.

## Phase 5 — Activities (spec §5/12)
- [ ] Define `ActivityId` separate from `DeviceCommand`.
- [ ] Define activity/activity-step models (sequential + per-step delay first).
- [ ] Implement Activity Manager (owns sequencing/status; submits via Command Manager).
- [ ] Run activities outside HTTP/input callbacks (FreeRTOS task/async model).
- [ ] Expose activity start/status via web API/UI.
- [ ] Define/document failure/cancellation behavior.
- [ ] Replace frontend hardcoded activity command lists with backend activity requests.

## Phase 6 — Distributed IR node
- [ ] Decide inter-board comms (ESP-NOW vs Wi-Fi) based on requirements (spec §14).
- [ ] Implement main-controller <-> IR-node command transport.
- [ ] Move IR transmission to ESP32 #2; route commands to correct node.
- [ ] Test reliability/coverage.

## Cross-cutting / debt
- [ ] Remove or gate temporary boot-time IR test send in `main.cpp`.
- [ ] Make IR receiver init/configurable when needed (currently commented out).
- [ ] Reconcile frontend/backend support matrices and status messaging with actual transport behavior.
- [ ] Add/validate device_manager unit test workflow (`components/device_manager/test/`).
- [x] Decide/document what `ESP_OK` means at each API boundary (spec §9, `docs/PROJECT_CONTEXT.md`).

## Open decisions (see spec §14)
- [ ] Inter-board comms mechanism (ESP32 #1 <-> #2).
- [ ] MAG555 control protocol.
- [ ] Television model/command set.
- [ ] Input-selection representation.
- [ ] Sink resolution rule (device-only vs per-command).
- [ ] Activity failure policy.
- [ ] Activity cancellation semantics.
- [ ] Device acknowledgement/state-feedback capability.
