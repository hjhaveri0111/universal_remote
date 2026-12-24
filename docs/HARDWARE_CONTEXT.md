# Hardware Context (for agents)

Hardware facts and local dev commands. Update when wiring, boards, serial port, captured codes, or verified device behavior changes. Do not invent codes or test results.

## Dev environment
- MCU/board: ESP32-WROOM-32, ELEGOO ESP32 dev board (USB-C)
- Framework: ESP-IDF 6.1.1, C++, VS Code workflow
- Host: macOS (Apple Silicon observed)
- Project: `~/Documents/Universal_Remote`
- Serial device observed: `/dev/cu.usbserial-0001` (confirm with `ls /dev/cu.*`)

Commands:
```bash
source ~/.espressif/v6.1.1/esp-idf/export.sh
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor   # exit monitor: Ctrl+]
```

## ESP32 board roles
| Board | Intended role | Status |
|---|---|---|
| ESP32 #1 | Main controller / web server / command orchestration | In use |
| ESP32 #2 | Remote IR transmitter node near equipment | Planned |
| ESP32 #3 | Spare / future expansion | Unassigned |

Inter-board comms undecided (ESP-NOW vs Wi-Fi candidates). Do not commit without evaluating requirements.

## IR wiring (main ESP32)
| Component | GPIO | Notes |
|---|---:|---|
| IR receiver output | GPIO23 | Physical board pin D23 = GPIO23. Do not move to GPIO27. |
| IR transmitter data | GPIO21 |  |

Both receiver and transmitter tested successfully.

## Target devices
| DeviceId (code) | Device | Model | Transport | Status |
|---:|---|---|---|---|
| `Receiver` (1) | AV receiver | Yamaha RX-V867 | IR | Volume Up works end-to-end (web UI -> command_manager -> ir_transmitter) |
| `Television` (0) | TV | model not recorded | IR expected | Not implemented |
| `SetTopBox` (2) | Set-top box | MAG555 | Undetermined (original remote appears wireless; has mic/Google Assistant) | Research required; do not assume Bluetooth |

## Yamaha RX-V867 captured IR codes (NEC-family / extended-NEC-style)
Preserve full 32-bit values. Do not assume commands share address bytes.

| Logical operation | 32-bit code | App status |
|---|---:|---|
| Volume Up | `0xE51A857A` | Implemented (hardcoded in `ir_transmitter`) and verified |
| Volume Down | `0xC8370D7A` | Captured; not wired in app |
| Power Toggle | `0xD52A817E` | Captured; not wired in app |

Semantics: `PowerToggle` is distinct from `PowerOn`/`PowerOff` and is not idempotent. Do not claim discrete Yamaha Power On/Off without verified codes/strategy.

## IR protocol notes (current implementation)
- RMT TX: 1MHz resolution, 38kHz carrier, 33% duty, NEC-style frame (9ms/4.5ms leader, 560us mark, 560/1690us space, LSB-first 32 bits, final mark). TX waits for completion (1000ms).
- RMT RX: 1MHz resolution, GPIO23, logs symbols; used for capture/verification.

## Safety / hygiene
- Wi-Fi credentials live in gitignored headers (`components/wifi_manager/wifi_credentials.h`, `main/wifi_secrets.h`). Do not print or commit them.
- Serial port can change; confirm before flash/monitor.
