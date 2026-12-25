# Best Practices for ESP32 Universal Remote (ESP-IDF / ESP32)

*Research updated: 2026-12-23. Project context: ESP32-WROOM-32, ESP-IDF v6.x C++, RMT TX on GPIO4, Wi-Fi STA web UI, planned IR RX learning + ESP-NOW. Current smoke-test slice: Web UI `Volume Up` for Yamaha RX-V867 (`Receiver`) transmits IR and the receiver responds (manual test path, not a product constraint).*

This document is a **citation-backed implementation knowledge base** for coding agents working on this repository. It prioritizes **Espressif official documentation and examples (ESP-IDF v6.1.1 where available)** and labels every non-trivial claim with either a source marker or an explicit classification:

- **Protocol fact** — documented timing/encoding of an IR protocol.
- **Implementation recommendation** — engineering guidance derived from cited docs/examples, or marked `Inference` with rationale.
- **Project-specific recommendation** — guidance tailored to this board, pinout, and architecture (`AGENTS.md`, `universal_remote_spec.md`).
- **Inference** — reasoning not stated verbatim in a source; includes a brief rationale. Never treat an `Inference` as a verified hardware or vendor fact.

## How to use this document (for agents)

1. **Check the marker on each claim.** `[RMT]`, `[NEC]`, etc. map to the exact URL in [Sources](#sources) below. A claim with no marker is explicitly labeled `Inference` or `Project-specific`.
2. **Do not promote `Inference` into code as fact.** Validate it against hardware, a datasheet, or a logic-analyzer capture before relying on it (`Inference` items are listed in [Citation gaps / needs hardware validation](#citation-gaps--needs-hardware-validation)).
3. **Use the layer rules in Section 4 and `AGENTS.md` as constraints**, not suggestions: sources express intent, Activity Manager orchestrates, Command Manager validates/dispatches, sinks translate to transport ops, drivers do hardware/protocol I/O.
4. **Use the current Yamaha RX-V867 `Volume Up` smoke-test path as a quick manual regression check when relevant**, but do not treat it as a product constraint or permanent architecture requirement.
5. **When adding a new claim**, add a consulted URL to Sources and an inline marker, or label it `Inference`/`Project-specific` with rationale. Do not invent citations or claim untested hardware results.

---

## Sources

Every inline marker (for example, `[RMT]`) in this document maps to one of the URLs below. All URLs listed were actually consulted; URLs that returned 404 or blocked content are excluded and noted in [Citation gaps](#citation-gaps--needs-hardware-validation).

### A. Official Espressif documentation (ESP-IDF)

| Marker | Source | Type |
|---|---|---|
| `[RMT]` | [Remote Control Transceiver (RMT) — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/rmt.html) | Official API guide |
| `[GPIO]` | [GPIO & RTC GPIO — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/gpio.html) | Official API reference |
| `[LEDC]` | [LED Control (LEDC) — ESP32, stable](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/ledc.html) | Official API reference |
| `[ESP-NOW]` | [ESP-NOW — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/network/esp_now.html) | Official API guide/reference |
| `[ESP-WIFI]` | [Wi-Fi — ESP32, stable](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/network/esp_wifi.html) | Official API reference |
| `[WIFI-PS]` | [Wi-Fi Performance and Power Save — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-guides/wifi-driver/wifi-performance-and-power-save.html) | Official driver guide |
| `[COEXIST]` | [RF Coexistence — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-guides/coexist.html) | Official API guide |
| `[NVS]` | [Non-Volatile Storage Library — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/storage/nvs_flash.html) | Official API guide/reference |
| `[STORAGE]` | [Storage API — ESP32, v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/storage/index.html) | Official API index |
| `[SPIFFS]` | [SPIFFS Filesystem — ESP32, stable](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/storage/spiffs.html) | Official API reference |
| `[UNITTEST]` | [Unit Testing in ESP32 — v6.1.1](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-guides/unit-tests.html) | Official testing guide |

### B. Official Espressif examples

| Marker | Source | Type |
|---|---|---|
| `[RMT-EX]` | [peripherals/rmt/ir_nec_transceiver](https://github.com/espressif/esp-idf/tree/master/examples/peripherals/rmt/ir_nec_transceiver) | Official example |
| `[RMT-EX-SRC]` | [ir_nec_transceiver_main.c (v6.1.1)](https://raw.githubusercontent.com/espressif/esp-idf/v6.1.1/examples/peripherals/rmt/ir_nec_transceiver/main/ir_nec_transceiver_main.c) | Official example source |
| `[ESP-NOW-EX]` | [wifi/espnow](https://github.com/espressif/esp-idf/tree/master/examples/wifi/espnow) | Official example |
| `[LITTLEFS-EX]` | [storage/littlefs (v6.1.1)](https://github.com/espressif/esp-idf/tree/v6.1.1/examples/storage/littlefs) | Official example |

### C. IR protocol references (community-maintained, not vendor datasheets)

| Marker | Source | Type |
|---|---|---|
| `[NEC]` | [SB-Projects: NEC Protocol](https://www.sbprojects.net/knowledge/ir/nec.php) | Community protocol reference |
| `[RC5]` | [SB-Projects: Philips RC-5 Protocol](https://www.sbprojects.net/knowledge/ir/rc5.php) | Community protocol reference |
| `[SIRC]` | [SB-Projects: Sony SIRC Protocol](https://www.sbprojects.net/knowledge/ir/sirc.php) | Community protocol reference |

### D. IR hardware & community practice

| Marker | Source | Type |
|---|---|---|
| `[ADAFRUIT-IR]` | [Adafruit Learning System: IR Sensor — Overview](https://learn.adafruit.com/ir-sensor/overview), [Testing an IR Sensor](https://learn.adafruit.com/ir-sensor/testing-an-ir-sensor), [Using an IR Sensor](https://learn.adafruit.com/ir-sensor/using-an-ir-sensor) | Community hardware guide |
| `[IRREMOTE-ESP]` | [IRremoteESP8266 Wiki: Adding support for a new IR protocol (raw)](https://raw.githubusercontent.com/wiki/crankyoldgit/IRremoteESP8266/Adding-support-for-a-new-IR-protocol.md) | Community library guide |

---

## 1) IR transmission best practices (ESP32)

### Recommended peripheral/driver (ESP-IDF 5/6)
**Implementation recommendation (official consensus): use RMT for IR TX/RX.**
- RMT was designed as an infrared transceiver and represents signals as **(duration, level)** symbol pairs in `rmt_symbol_word_t` with programmable tick resolution; the driver covers both physical and data-link layers of an IR frame. `[RMT]`
- TX supports **carrier modulation**, **hardware loop/repeat transmissions**, **interrupt/DMA-backed transfer**, and an **encoder abstraction** (`rmt_encoder_handle_t`) that separates protocol encoding from channel/transport setup. `[RMT]`
- Prefer the **new driver APIs** (`driver/rmt_tx.h`, `driver/rmt_rx.h`, `driver/rmt_encoder.h`: `rmt_new_tx_channel()`, `rmt_transmit()`, `rmt_apply_carrier()`), not pre-IDF v5 legacy APIs; the official NEC example uses this model. `[RMT]` `[RMT-EX]` `[RMT-EX-SRC]`
- `[GPIO]` confirms GPIO4 is a usable general-purpose pin with ADC2/RTC alternate functions and no SPI0/1 flash reservation; peripheral signals can be routed to any GPIO through the GPIO matrix. `[GPIO]`

**Alternatives (when/why not):**
- **LEDC** provides hardware PWM (e.g., a 38 kHz carrier) `[LEDC]`, but mark/space gating and buffering still need separate logic. `Inference`: software-gated PWM is more fragile than RMT's hardware symbol timing under load, so LEDC is only for constrained experiments or carrier-generation experiments.
- **GPIO bit-banging** is `Inference` (not recommended): busy loops/timers are sensitive to interrupts and Wi-Fi/RTOS load, whereas RMT offloads edge timing to hardware. `[RMT]`
- **I2S/SPI waveform tricks** are `Inference`: possible for exotic waveforms but higher complexity and poor fit for NEC/RC5/SIRC compared to RMT. `[RMT]`

### Carrier generation, duty cycle, modulation
**Implementation recommendation (official consensus):** configure carrier on the TX channel via `rmt_carrier_config_t` + `rmt_apply_carrier()`. `[RMT]`
- `rmt_carrier_config_t` exposes `frequency_hz`, `duty_cycle`, `flags.polarity_active_low`, and `flags.always_on` (TX-only, keeps carrier running after data finishes). `[RMT]`
- Official NEC example: `frequency_hz = 38000`, `duty_cycle = 0.33` (33%). `[RMT]` `[RMT-EX-SRC]`
- **Protocol fact:** NEC uses a 38 kHz carrier with recommended 1/4 or 1/3 duty cycle; RC5 uses 36 kHz (1/4 or 1/3 duty); Sony SIRC uses 40 kHz (1/4 or 1/3 duty). `[NEC]` `[RC5]` `[SIRC]`
- **Implementation recommendation:** default to 38 kHz / 33% duty for NEC unless a device needs otherwise; keep carrier frequency, duty, and polarity configurable per device/profile because a universal remote must support 36/40/other carriers. `Inference`: this follows directly from the per-protocol carrier differences in `[NEC]` `[RC5]` `[SIRC]` and the per-channel carrier config in `[RMT]`.
- **Implementation recommendation:** leave `always_on = false` for remote-control frames so no carrier leaks during idle gaps. `Inference`: idle carrier wastes power and can confuse receiver AGC; `[RMT]` documents `always_on` as keeping carrier after transmission.
- Keep carrier config separate from encoded symbols; RMT applies carrier at the channel level. `[RMT]`

### Timing accuracy, resolution, buffering, jitter (field notes)
**Implementation recommendation (official consensus):**
- Choose `resolution_hz` to match protocol granularity. Each `rmt_symbol_word_t` holds two durations (`duration0`, `duration1`) plus level bits, each duration a 15-bit field. `[RMT]`
- Official NEC example uses **1 MHz (1 tick = 1 µs)** — a direct fit for 560 µs pulses and 9000 µs leaders. `[RMT-EX-SRC]` `[NEC]`
- `Inference`: avoid very high resolution (e.g., 10 MHz) because 15-bit duration counters cap the longest encodable span (~6.5 ms at 10 MHz vs ~32.7 ms at 1 MHz); avoid very low resolution because it quantizes 560 µs edges. Rationale: 15-bit duration field `[RMT]` + NEC timing base `[NEC]`.
- `mem_block_symbols` sizes channel memory in `rmt_symbol_word_t` units. In normal (non-DMA) mode it controls the dedicated memory block owned by the channel and must be at least 64 (official example uses 64 = 256 bytes, and 64 symbols suffice for a standard NEC frame); with `with_dma` enabled it sets the internal DMA buffer size (docs give 1024 as an example, and note increasing `mem_block_symbols` does not help loop-transmission size when DMA is enabled). `[RMT]` `[RMT-EX-SRC]`
- `trans_queue_depth` allows multiple pending transactions. `[RMT]`
- Use `rmt_tx_wait_all_done()` or the TX-done callback before recycling payload memory: `rmt_transmit()` builds a descriptor and enqueues it for the ISR, so **the transaction may not even have started when `rmt_transmit()` returns**. `[RMT]`
- `Inference` (project-specific): pin the RMT driver's ISR to a CPU core separate from interrupt-heavy Wi-Fi when layout permits; `[RMT]` recommends separate-core placement to avoid competing with Wi-Fi/Bluetooth interrupts.

**Field note — ISR/task context and cache safety:**
- RMT event callbacks (`rmt_tx_register_event_callbacks()`, `rmt_rx_register_event_callbacks()`) run in **ISR context**: never block; only call FreeRTOS `FromISR` APIs. `[RMT]`
- `rmt_encoder_t::encode` also runs in ISR context; the docs highly recommend placing encoders in IRAM to avoid cache misses. With `CONFIG_RMT_TX_ISR_CACHE_SAFE` / `CONFIG_RMT_RX_ISR_CACHE_SAFE`, callbacks, called functions, and their variables/`user_data` must be IRAM/SRAM-resident (`RMT_ENCODER_FUNC_ATTR`). `[RMT]`
- Built-in encoders: `rmt_new_copy_encoder()` for constant symbols (e.g., leader), `rmt_new_bytes_encoder()` for dynamic payload bytes via `bit0`/`bit1` symbol definitions, and `rmt_new_simple_encoder()` for callback-driven symbol generation (callback must not block; return 0 when out of space and it will be called again). `[RMT]`

**Field note — Wi-Fi jitter myth vs TX start latency:**
- **Myth:** "Wi-Fi interrupts corrupt IR pulse widths." Once a transaction is loaded into RMT memory, hardware generates carrier-modulated edge timing; normal CPU/RTOS/Wi-Fi jitter does not change waveform durations. `[RMT]`
- **Real risks:** (1) **TX start latency** — `rmt_transmit()` queues work to the ISR, so a busy CPU/interrupt-disabled window can delay the *start* of a frame; `[RMT]`, `[WIFI-PS]` (coexistence time-slicing RF). (2) **Buffer underrun / encoder delay** — docs explicitly warn that if encoding is prolonged (logging/tracing) or delayed by interrupt latency/preemption, the hardware transmitter can read memory before the encoder writes it and send stale data; mitigation is increasing `mem_block_symbols` in steps of 64 and putting the encoder in IRAM with `IRAM_ATTR`. `[RMT]`
- `Inference`: Wi-Fi coexistence/RF time-slicing `[COEXIST]` affects Wi-Fi/ESP-NOW airtime, not the already-loaded RMT waveform; treat IR transmission latency as a scheduling problem and ESP-NOW loss/latency as an RF coexistence problem. Validate worst-case start latency on hardware.

### Common protocol encoding considerations (NEC, RC5, Sony SIRC)
**Implementation recommendation:** separate protocol encoder/decoder from transport (RMT channel) and from device command semantics. `[RMT]` `[RMT-EX-SRC]`

- **NEC (protocol fact; used by Yamaha in this project):**
  - 38 kHz carrier; pulse-distance encoding; 560 µs carrier burst per pulse (~21 cycles); recommended duty 1/4 or 1/3. `[NEC]`
  - Leader: 9 ms mark + 4.5 ms space. Bit `0` = 560 µs mark + 560 µs space; bit `1` = 560 µs mark + 1690 µs space; one extra 560 µs trailing burst marks the end. LSB first. `[NEC]` `[RMT-EX-SRC]`
  - Standard frame: 8-bit address + inverted address + 8-bit command + inverted command (32 bits); extended NEC uses 16-bit address with command inversion preserved. **Protocol fact:** a key is sent once while held, then a **repeat code every 110 ms** (9 ms mark + 2.25 ms space + 560 µs burst). `[NEC]`
  - Official example encodes these timings as `NEC_LEADING_CODE_*`, `NEC_PAYLOAD_ZERO/ONE_*`, `NEC_REPEAT_CODE_*` constants and uses a chained copy + bytes encoder. `[RMT-EX-SRC]`
- **RC5 (protocol fact):** 36 kHz carrier, bi-phase/Manchester coding, constant 1.778 ms bit time, two start bits, 3rd toggle bit inverted on each key release, 5-bit address + 6-bit command MSB first, 14 bits ≈ 25 ms; repeated **every 114 ms** while held with the toggle bit unchanged. Extended RC5X repurposes S2 for a 7th command bit. `[RC5]`
- **Sony SIRC (protocol fact):** 40 kHz carrier, pulse-width encoding with 0.6 ms spaces; start burst 2.4 ms; bit `1` = 1.2 ms burst, bit `0` = 0.6 ms burst; LSB first; 12/15/20-bit variants (7-bit command first, then 5- or 8-bit address; 20-bit adds 8 extended bits); full frame repeated **every 45 ms** while held; receiver waits ≥10 ms after 12 or 15 bits to disambiguate variants. `[SIRC]`
- **Implementation recommendation:** model each protocol by carrier, timing base, symbol/bit encoding, frame structure, repeat rule, and inter-frame gap; do not hardcode NEC assumptions into the command manager/sink API. `[NEC]` `[RC5]` `[SIRC]` `[RMT]`

### Hardware considerations (IR LED drive, transistor/MOSFET, resistor, range)
**Implementation recommendation (`Inference` — electronics practice; no vendor transistor/LED datasheet consulted):**
- Do **not** drive an IR LED directly from an ESP32 GPIO for usable range. `Inference`: ESP32 GPIO pads are 3.3 V logic with limited drive capability `[GPIO]`, while IR LEDs used for remote control need pulsed currents well above a GPIO's safe output current. Validate the exact current budget against the ESP32 datasheet and LED datasheet before finalizing values (see [Citation gaps](#citation-gaps--needs-hardware-validation)).
- Use a **low-side NPN transistor or logic-level N-MOSFET** with a GPIO → base/gate resistor, plus an LED series resistor; size the resistor from `Vsupply − Vf(LED) − VCE(sat)` (or MOSFET `RDS(on)` drop) divided by desired peak LED current, accounting for the low average duty cycle of carrier × protocol. `Inference`: standard switch-mode LED drive practice; not sourced from a datasheet here.
- Prefer a separate 5 V supply for LED current with a **common ground** to the ESP32. `Inference`: keeps high pulsed LED currents off the ESP32 rail while sharing the 3.3 V logic reference.
- Use a 940 nm IR LED matched to the receiver's peak sensitivity. `[ADAFRUIT-IR]` notes ~940 nm peak response for common demodulated IR detectors and 800–1100 nm sensitivity range; verify the specific LED/receiver pair.
- Keep RMT output wiring short. `Inference`: reduces ringing/EMI at ~38 kHz carrier edges; no project EMI measurement exists yet.

**Project-specific recommendation:** the working path is GPIO4 → IR LED circuit on ESP32-WROOM-32. Preserve that electrical path; only improve driver circuitry/parameters with hardware validation. `[GPIO]`

### Repeat/hold behavior for volume keys etc.
**Protocol facts:** NEC sends a short repeat code every 110 ms while held `[NEC]`; RC5 repeats the full frame every 114 ms with the toggle bit held `[RC5]`; SIRC repeats full frames every 45 ms `[SIRC]`.
**Implementation recommendation:** model repeats explicitly per protocol (`Inference`: protocol repeat cadences in `[NEC]` `[RC5]` `[SIRC]` mapped onto command/activity semantics).
- Represent commands as semantic actions (`VolumeUp`, `VolumeDown`) with interaction mode (`once`, `repeat_while_held`, `n_times`).
- In the IR sink/protocol layer, translate to protocol-correct repeat behavior; add a minimum inter-frame gap, cap repeat rate, and provide stop-on-release/cancel.
- `Inference`: a hold-to-repeat UX should not be implemented by blindly spamming full frames from a web handler; repeat cadence is a protocol concern. `[NEC]` `[RC5]` `[SIRC]`
- Expose accepted/sent state clearly (see Section 4).

---

## 2) IR receiving/decoding/learning best practices (ESP32)

### Recommended approach on ESP32 (RMT RX)
**Implementation recommendation (official consensus): use RMT RX for capture/decoding.** `[RMT]` `[RMT-EX-SRC]`
- Configure an RX channel with `rmt_new_rx_channel()`, register `on_recv_done`, enable the channel, then call `rmt_receive()` with `rmt_receive_config_t` thresholds and a symbol buffer. `[RMT]`
- `rmt_receive_config_t` is transaction-specific: to start another reception, call `rmt_receive()` again. `[RMT]`
- Official NEC example settings: `resolution_hz = 1 MHz`, `mem_block_symbols = 64`, `signal_range_min_ns = 1250` (shorter than the 560 µs shortest NEC pulse, filters glitches), `signal_range_max_ns = 12000000` (longer than the 9000 µs leader, ends reception on idle), `raw_symbols[64]`, and ±200 µs decode tolerance (`EXAMPLE_IR_NEC_DECODE_MARGIN`). `[RMT-EX-SRC]`
- **Field note — ISR → queue → task:** the RX-done callback calls `xQueueSendFromISR()` and a lower-priority task parses symbols; callbacks run in ISR context and must not block. `[RMT]` `[RMT-EX-SRC]`
- `Inference`: RMT hardware edge timestamping has higher fidelity under Wi-Fi load than GPIO ISR timing, because the ISR only handles receive completion instead of per-edge timestamps. `[RMT]`

### Demodulated vs raw receiver modules (TSOP vs VS1838B vs raw) tradeoffs
**Protocol/hardware facts:** demodulated IR detector modules contain a photocell, bandpass filter, AGC, and demodulator tuned to a carrier (commonly 38 kHz); they output a **digital envelope** (low when modulated IR is detected, high otherwise), require 3–5 V supply in the Adafruit PNA4602 example, and are commonly paired with a 940 nm LED. `[ADAFRUIT-IR]`

| Option | Examples | Pros | Cons | Best for |
|---|---|---|---|---|
| Demodulated IR receiver (AGC + bandpass + demod) | TSOP38238/TSOP38438, VS1838B, TSOP48xx family | Clean logic-level mark/space envelope; ambient-light rejection; straightforward decoding | Carrier filtered (38 kHz-pass); 36/40/56 kHz or raw carrier details may be attenuated/lost; AGC can distort very short/long bursts | **Default for learning/receiving NEC/RC5/SIRC** `[ADAFRUIT-IR]` `[NEC]` |
| "Generic" demodulated modules (VS1838B clones) | VS1838B | Cheap, common | Looser specs/noise sensitivity than branded parts (`Inference`: based on community reports; no datasheet consulted) | Prototyping only; validate reliability |
| Raw photodiode/phototransistor + analog front end | photodiode + amp/comparator | Captures true carrier and unknown modulations; needed for carrier-frequency learning | Noisier analog design, larger symbol buffers, more CPU load (`Inference`) | Advanced universal learning; unknown carrier analysis |

**Field note — IR receiver 3.3 V vs 5 V:**
- `[ADAFRUIT-IR]` describes demodulated detectors powered from 3–5 V, with output low on detection and high otherwise (5 V in its PNA4602/4×AA bench setup).
- ESP32 GPIO pins are 3.3 V logic; do not treat them as 5 V tolerant without checking the ESP32 datasheet (see [Citation gaps](#citation-gaps--needs-hardware-validation)). `[GPIO]` documents pin drive/internal pullups but is not an absolute-maximum-rating source.
- `Inference`: power a TSOP38xx-class module from **3.3 V** so its output pull-up cannot exceed the ESP32 rail, or use a level shifter/resistor divider if the module must run at 5 V. Rationale: demodulated receivers idle with their output pulled high `[ADAFRUIT-IR]`; a 5 V pull-up into a 3.3 V GPIO is a risk. Validate with the actual receiver datasheet and measure the idle output voltage on hardware.
- `Inference`: add a small series resistor or external pull-up as needed only after checking the module's output stage; `[GPIO]` notes `gpio_config()` overwrites all current IO settings, so avoid conflicting pin configuration between RMT RX and simple GPIO use.

**Project-specific recommendation:** start with a **3.3 V demodulated 38 kHz receiver** (TSOP38xx-class preferred over generic clones) for Yamaha/common AV remotes. Treat carrier as "assumed/configured" (default 38 kHz) for demodulated capture; store carrier metadata, but do not claim measured carrier unless using raw capture hardware.

### Capturing unknown signals (learning) and storing them for replay
**Implementation recommendation (community consensus backed by `[IRREMOTE-ESP]` and `[RMT-EX-SRC]`):** capture raw timings, then optionally decode.
- IRremoteESP8266's documented workflow for an unknown protocol is: obtain the **original** remote, capture `uint16_t rawData[]` via a demodulated receiver + dump program, analyze raw timings with `auto_analyse_raw_data.py`, then implement send/decode with unit tests. `[IRREMOTE-ESP]`
- Learning flow should support two levels:
  1. **Decode known protocol** (preferred): store protocol name + address/command/value + bit length + carrier + repeat rule. `[NEC]` `[RC5]` `[SIRC]`
  2. **Raw capture fallback**: store normalized mark/space durations (µs) + configured carrier for unknown protocols. `[IRREMOTE-ESP]` `[RMT-EX-SRC]`
- For raw capture, record the full frame including leader and trailing gap context; keep repeat frames separate. `Inference`: needed to replay protocol-specific repeats and frame-end gaps. `[NEC]` `[SIRC]`
- Normalize/quantize timings to µs on storage but preserve enough fidelity; replay the stored raw symbol sequence via RMT. `[RMT]` `[IRREMOTE-ESP]`

**Recommended schema (project-specific):**
- `schema_version`
- `name/id`, `device`, `command`
- `capture_type`: `decoded` | `raw`
- `protocol` (if decoded), `protocol_variant`
- `carrier_hz` (and duty if known)
- `address`, `command`, `value`, `bits`, `flags` (LSB/MSB, inverted fields, toggle)
- `raw_symbols_us[]` or RMT-symbol-like pairs (durations + levels)
- `repeat_mode` (`none`, `nec_repeat`, `full_frame_repeat`, `custom`) and `repeat_gap_us`
- `source` metadata (timestamp, GPIO, receiver type, signal quality score)

**Storage medium (implementation recommendation):**
- `[NVS]` is a fault-tolerant, wear-levelled key–value store in SPI NOR flash, works best for **many small values** rather than a few large strings/blobs (string limit 4000 bytes; blob limit 508,000 bytes or 97.6% of partition size − 4000 bytes, whichever is lower; keys and namespace names ≤ 15 characters; ≤ 254 namespaces). `[NVS]`
- For larger raw-capture libraries, use a filesystem partition: `[SPIFFS]` is wear-levelled, optimized for SPI NOR flash and small partitions/low throughput; `[LITTLEFS-EX]` describes LittleFS as power-fail-resilient with built-in wear levelling and registered through VFS (`esp_vfs_littlefs_register`, POSIX functions). `[STORAGE]` notes LittleFS for small partitions/low throughput and FAT for standard/file-exchange use.
- **Project-specific recommendation:** abstract storage behind a `CodeStore` interface so NVS vs filesystem can change without touching protocol/sink logic.
- `[NVS]` caveat: NVS RAM footprint ~22 KB per 1 MB of partition plus ~5.5 KB per 1000 keys, and init takes ~0.5 s per 1000 keys; test init time with the expected key history to avoid watchdog timeouts.

### Decoding libraries/approaches
**Options:**
- **Official ESP-IDF RMT example (`ir_nec_transceiver`)**: ISR → queue → task pattern, range checks with tolerance, copy + bytes encoder. Best ESP-IDF-native baseline. `[RMT-EX-SRC]`
- **IRremoteESP8266**: mature protocol coverage and raw-capture analysis workflow; useful as a **reference for protocol knowledge/test vectors**, but Arduino-ecosystem code, not a drop-in ESP-IDF component. `[IRREMOTE-ESP]` `Inference`: porting concepts/test vectors is lower risk than taking a direct runtime dependency that fights ESP-IDF component boundaries.
- **Custom decoders**: reasonable for a small protocol set (NEC first); keep them table-driven/testable. `Inference`: aligns with `[UNITTEST]` guidance on isolating dependencies and mocking hardware.

**Project-specific recommendation:** implement an ESP-IDF-native NEC encoder/decoder first (aligned with the Yamaha NEC path) using the official example's structure; add a generic raw-capture path before adding many protocol decoders. `[RMT-EX-SRC]` `[IRREMOTE-ESP]`

### Noise filtering, signal validation, edge cases
**Implementation recommendation:** filter early (hardware + RMT config), validate late (protocol decoder). `[RMT]` `[RMT-EX-SRC]`
- `signal_range_min_ns` ignores short glitches (example: 1250 ns); tune below the protocol's shortest valid pulse. `[RMT-EX-SRC]`
- `signal_range_max_ns` ends reception on idle (example: 12 ms > 9 ms NEC leader). For learning unknown protocols, use a wider `max` window / idle-timeout strategy; may require two-pass capture settings. `Inference`: based on the example's threshold rationale and `[SIRC]`'s ≥10 ms inter-frame wait. `[RMT-EX-SRC]` `[SIRC]`
- Size `mem_block_symbols`/DMA buffer for the longest expected raw capture. If the buffer is too small, excess symbols are discarded; `en_partial_rx` (where supported) delivers multiple receive-complete events so a larger capture can be streamed. `[RMT]`
- Official NEC example switches on symbol count: **34 symbols = normal frame**, **2 symbols = repeat frame**; checks leading, bit0/bit1, and repeat durations with ±200 µs tolerance. `[RMT-EX-SRC]`
- Validate leader, bit count, stop bit, and (where expected) address/command inverse bytes, but **do not reject all non-standard variants** — `[NEC]` documents extended 16-bit-address NEC that sacrifices address inversion.
- Deduplicate repeats and debounce: report one "press", then repeat events with timestamps. `[NEC]` `[RC5]` `[SIRC]`
- Handle partial frames/overwrite: discard and restart cleanly; in the ISR callback only queue data (`xQueueSendFromISR`), parse in task context. `[RMT]` `[RMT-EX-SRC]`
- **Edge cases (`Inference` unless cited):** ambient light/CFL/sunlight causing spurious short pulses `[ADAFRUIT-IR]` (noise rejection); wrong carrier on a demodulated receiver stretching/shortening marks `[ADAFRUIT-IR]`; long-press repeats vs distinct presses `[NEC]` `[RC5]` `[SIRC]`; inverted receiver polarity — handle via RMT `invert_in` or software normalization `[RMT]`.

---

## 3) ESP-NOW best practices for remote/control use

### When/why to use ESP-NOW vs Wi-Fi/HTTP/BLE for remote control
**Official positioning:** ESP-NOW is a connectionless Wi-Fi protocol that encapsulates application data in vendor-specific action frames for remote controlling and similar low-overhead uses. `[ESP-NOW]`
- Use **ESP-NOW** for quick local peer-to-peer control messages between ESP32-family peers with small payloads, accepting occasional air loss or adding app-level ACK/retry. `[ESP-NOW]` `[ESP-NOW-EX]`
- Use **Wi-Fi HTTP/MQTT/WebSocket** for phone/browser UI, LAN integration, observability, or internet routing. `Inference`: ESP-NOW is connectionless link-layer framing `[ESP-NOW]`, whereas this project's web UI already runs over Wi-Fi STA.
- Use **BLE** for phone pairing/GATT UX or non-ESP interop. `Inference`: outside the cited ESP-NOW docs; BLE coexistence is documented in `[COEXIST]` but BLE protocol selection is a product decision.
- **Project-specific recommendation:** ESP-NOW is a secondary control transport (ESP32 remote node → controller/gateway) alongside the Wi-Fi STA web UI.

### Pairing/peer management, security (PMK/LMK), encryption
**Implementation recommendation (official docs):** explicitly manage peers and keys. `[ESP-NOW]`
- Wi-Fi must be started before ESP-NOW transmits; recommended order is start Wi-Fi → `esp_now_init()`, and shutdown `esp_now_deinit()` → stop Wi-Fi. `esp_now_deinit()` deletes all paired peer info. `[ESP-NOW]`
- Add peers via `esp_now_add_peer()` before sending; a broadcast MAC peer must be added before broadcast sends. A **receiving** device does not need to add peers to receive broadcast or unencrypted unicast, but **must** add the sender peer with matching LMK to receive encrypted unicast. `[ESP-NOW]`
- PMK (Primary Master Key) and LMK (Local Master Key) are **16 bytes**; PMK encrypts LMKs with AES-128 (`esp_now_set_pmk()`); if unset, a **default PMK** is used. LMK encrypts action frames with CCMP; if unset, the frame is **not encrypted**. `[ESP-NOW]`
- **Multicast/broadcast encryption is not supported.** `[ESP-NOW]`
- Capacity: max **20 paired devices**, max **17 encrypted peers** (default limit **7**, configurable via `CONFIG_ESP_WIFI_ESPNOW_MAX_ENCRYPT_NUM`). `[ESP-NOW]`
- **Implementation recommendation:** set a unique PMK and per-peer LMK during pairing; never ship default keys in production; validate sender MAC + message type/length/version/seq and treat MAC-layer success as delivery-to-peer-radio, not command execution. `Inference`: combines the default-PMK/unencrypted-frame facts in `[ESP-NOW]` with standard command-authentication practice.

### Message format, acknowledgements/retries, idempotency
**Official guidance:** `ESP_NOW_SEND_SUCCESS` in the send callback means data was received at the **MAC layer**, not guaranteed by the application layer; docs explicitly recommend sending an ACK back, retransmitting on ACK timeout, and assigning a **sequence number to drop duplicate data**. Failure causes include missing peer, channel mismatch, and air loss. `[ESP-NOW]`

**Implementation recommendation — envelope (project-specific design):**
- `version` (u8), `msg_type` (u8: command/ack/state/pairing/heartbeat), `seq` (u16/u32 rolling counter per sender), `src_id`/`dest_id` (optional), `command_id`, `payload_len` + payload, `crc32` or auth field. `Inference`: compact header fits well within the 250-byte compatibility limit `[ESP-NOW]` and carries the seq needed for dedupe.
- **Ack/retry:** use `esp_now_register_send_cb()` for MAC status, plus app-level ACK with bounded retries (e.g., 2–3 attempts) and short backoff; keep the same `seq` on retries. `[ESP-NOW]` `Inference`: small retry budget avoids flooding a shared 2.4 GHz channel.
- **Idempotency:** receiver dedupes by `(sender_mac/src_id, seq)` in a sliding window; prefer idempotent commands (`SetPowerOn`, `SelectInputHDMI1`) over toggles; dedupe is mandatory for non-idempotent/toggle commands to prevent double volume-step on retry. `[ESP-NOW]` (seq/dedupe) + `Inference` (command modeling).

### Field note — ESP-NOW channel mismatch under Wi-Fi STA
**Official facts:** `[ESP-NOW]`
- `esp_now_peer_info_t::channel` range 0–14. If **0**, data is sent on the current STA/SoftAP channel; otherwise the configured channel **must match** the local interface's channel.
- `esp_now_send()` returns `ESP_ERR_ESPNOW_CHAN` on channel mismatch and `ESP_ERR_ESPNOW_IF` on interface mismatch; other errors include `ESP_ERR_ESPNOW_NOT_FOUND` (peer missing) and `ESP_ERR_ESPNOW_NO_MEM` (delay before next send). `[ESP-NOW]`
- Many failures stem from **channel mismatch**; with STA connected to an AP, the AP dictates the channel. `[ESP-NOW]` `[WIFI-PS]`
- **Connectionless power save:** when STA is connected, connectionless Interval start aligns with TBTT; sending and receiving peers connected to the **same AP** and transmitting inside `WIFI_EVENT_CONNECTIONLESS_MODULE_WAKE_INTERVAL_START` improves packet reception success rate. Default Interval/Window mode keeps RF/PHY/BB on when there is no non-Wi-Fi coexistence. On ESP32, TBTT timing is affected by DFS, which must be disabled for TBTT-based window sync. `[WIFI-PS]`
- `WIFI_PS_MIN_MODEM` is the default STA power-save mode: wakes every DTIM; RX delay can equal the DTIM cycle. `WIFI_PS_NONE` disables modem sleep and minimizes real-time RX delay at higher power cost. In coexist mode Wi-Fi stays active only during its RF time slice even with `WIFI_PS_NONE`. `[WIFI-PS]` `[COEXIST]`
- **Implementation recommendation:** under STA, set peer `channel = 0` (follow current STA channel) or track AP channel on reconnect/roam; log `ESP_ERR_ESPNOW_CHAN`/`ESP_ERR_ESPNOW_IF` and peer/channel state. `[ESP-NOW]` `[WIFI-PS]`
- **Field note — Wi-Fi STA lifecycle:** `esp_wifi_init()` must precede all other Wi-Fi APIs and starts the Wi-Fi task (use `WIFI_INIT_CONFIG_DEFAULT`); the default mode is `WIFI_MODE_STA`, followed by `esp_wifi_start()` and `esp_wifi_connect()`. `[ESP-WIFI]` `esp_wifi_connect()` attempts connection only once, so enable `failure_retry_cnt` or implement application reconnection on disconnect events. `[ESP-WIFI]` `esp_wifi_get_channel()` / `esp_wifi_get_home_channel()` report the active channel, while `esp_wifi_set_channel()` is not stored in NVS; `Inference`: re-check ESP-NOW peer channel state after reconnect or Wi-Fi restart. `[ESP-WIFI]` `[ESP-NOW]`
- **Project-specific recommendation:** keep Wi-Fi STA + web UI as the primary admin path; run ESP-NOW on the same STA interface/channel, never assume a fixed channel unless the AP channel is fixed.

**Field note — callback context, packet loss, send pacing:**
- Send and receive callbacks run from a **high-priority Wi-Fi task**: do not do lengthy operations; post to a queue for a lower-priority task. `[ESP-NOW]`
- Too short an interval between `esp_now_send()` calls can **disorder send callbacks**; send the next frame only after the previous send callback returns. `[ESP-NOW]`
- `esp_now_set_peer_rate_config()` must be called after `esp_wifi_start()` and `esp_now_add_peer()`. `[ESP-NOW]`
- RF coexistence with BLE time-slices the single 2.4 GHz radio; ESP-NOW RX is stable in STA mode in Espressif's coexistence table. `[COEXIST]`

### Range/reliability tips, payload size limits
**Official facts:** `[ESP-NOW]`
- Default bit rate **1 Mbps**; v1.0 max payload **250 bytes**, v2.0 max **1470 bytes**. v2.0 devices receive both v1.0 and v2.0; v1.0 devices only receive v1.0, and may truncate or discard v2.0 packets > 250 bytes.
- Use `esp_now_get_version()` to check local version. `[ESP-NOW]`
- Max 20 peers; ≤17 encrypted (default 7). `[ESP-NOW]`

**Implementation recommendation:** keep control payloads ≤ 250 bytes (mixed-version safety) and ideally < 32–64 bytes to reduce airtime/loss risk; keep antennas clear of metal/noise sources (`Inference`: RF layout practice); use app ACK + bounded retry + seq dedupe for critical commands. `[ESP-NOW]`

---

## 4) General universal-remote architecture/firmware best practices

### Separation of concerns
**Implementation recommendation / project rule:** keep command semantics, orchestration, protocol encoding, and hardware transport separate. `[RMT]` demonstrates encoder/transport separation; `[AGENTS.md]` and `universal_remote_spec.md` define this project's non-negotiable boundaries.

Recommended layers:
1. **Command Source** (web UI, physical button, ESP-NOW input, automation): emits intent (`device=receiver`, `action=volume_up`, `interaction=once/repeat`).
2. **Activity/Orchestration Manager**: maps activities to device commands, handles timing/order/retry policy.
3. **Command Manager / Dispatcher**: validates command, resolves device profile, enforces policy, routes to sink, tracks lifecycle state.
4. **Device/Protocol Profile**: declarative protocol + codes (`NEC`, address, command, carrier, repeat rule). `[NEC]`
5. **Transport Sink** (IR sink, ESP-NOW sink, future BLE/Wi-Fi sink): translates logical transport request into transport-specific ops.
6. **Driver/Codec** (RMT IR TX/RX, ESP-NOW stack, IR protocol codec): hardware/protocol I/O details. `[RMT]` `[ESP-NOW]`

**Do not do this:**
- No IR timings in web handlers.
- No ESP-NOW/Wi-Fi/RMT calls from activity logic directly.
- No "activity" encoded as a normal `DeviceCommand` enum/value.
- No IR/Bluetooth/Wi-Fi protocol or hardware details in Command Manager.

`Inference`: these boundaries make each layer independently unit-testable with mocks, matching ESP-IDF's documented rationale for reducing hardware dependencies in tests. `[UNITTEST]`

### Storing learned codes (NVS, filesystem) and data formats
**Implementation recommendation:** define a versioned schema (`schema_version`) from day one; store a canonical logical command mapping separate from captured raw blobs:
- Device profile: name, type, protocol defaults.
- Command map: logical action → encoded signal reference.
- Signal blob: decoded or raw capture. `[IRREMOTE-ESP]` `[NVS]`
- Prefer compact binary/TLV (or CBOR) blobs in NVS; JSON is fine for export/debug or a filesystem if size permits. `Inference`: `[NVS]` recommends NVS for many small values and a filesystem for large blobs/strings `[STORAGE]` `[SPIFFS]` `[LITTLEFS-EX]`.
- Validate on load (version/CRC/ranges); fail safely to "unknown code" rather than sending garbage. Plan schema migrations. `Inference`: general storage hygiene.

**NVS vs filesystem:**
- NVS: fault-tolerant, wear-levelled, append-log key/value store with power-off recovery (except the value being written during power loss); best for small key/value config and a few learned codes. `[NVS]`
- LittleFS/SPIFFS: better for many raw captures and export/import; LittleFS has built-in wear levelling `[LITTLEFS-EX]`, SPIFFS is wear-levelled for small SPI NOR partitions `[SPIFFS]`. `[STORAGE]` recommends high-level APIs (`esp_partition` or filesystem) over low-level flash driver APIs, and notes main-flash access affects whole-system performance.

### Handling "accepted vs sent vs confirmed" state
**Implementation recommendation:** model command lifecycle explicitly. `Inference` (distributed/embedded state modeling; grounded in `[ESP-NOW]`'s MAC-vs-application delivery distinction):
- `accepted`: request validated and queued/authorized.
- `dispatched`: handed to sink/driver.
- `encoded`: protocol frame prepared (optional).
- `transmitted` / `sent`: transport reported submission to medium (RMT transaction completed; ESP-NOW MAC-layer `ESP_NOW_SEND_SUCCESS`). `[RMT]` `[ESP-NOW]`
- `acknowledged`: remote peer/application ACK received (ESP-NOW app protocol). `[ESP-NOW]`
- `device_confirmed`: actual device state change observed (power sensor, HDMI-CEC, state query; IR RX echo usually impossible). **Rare for one-way IR.**
- `failed` / `timeout` / `cancelled`: with reason code.

**Important:** for one-way IR, `transmitted` is usually the highest honest certainty. Do not report `device_confirmed` without real feedback; do not report `acknowledged` from `ESP_NOW_SEND_SUCCESS` alone. `[ESP-NOW]`

### Testing/debugging strategies
**Implementation recommendation:** test at each layer with captured evidence. `[UNITTEST]` `[RMT-EX-SRC]` `[IRREMOTE-ESP]`
- **Bench bring-up:** known-good NEC transmit (current Yamaha Volume Up smoke test) as a quick manual check when relevant (not a product constraint).
- **Logic analyzer / oscilloscope:** capture GPIO4 output and/or LED driver input; verify carrier frequency, duty, mark/space timings, and repeat gaps. `[NEC]` `[RMT-EX-SRC]`
- **IR receiver dump:** use RMT RX symbol logger (official example prints `{level:duration}` pairs) and compare to expected NEC timings. `[RMT-EX-SRC]`
- **Loopback tests:** IR LED → TSOP receiver at short distance for TX/RX pipeline validation. `Inference`: practical bench technique; `[ADAFRUIT-IR]` documents the detector test setup.
- **Protocol unit tests:** Unity target-based tests (`TEST_CASE`, component `test/` subdir with `REQUIRES unity`) and host-based tests with CMock where hardware dependencies can be mocked; ESP-IDF recommends mocking lower-layer hardware to test edge cases reliably. `[UNITTEST]`
- **Capture fixtures:** save raw learned captures as test vectors for replay/decoder regression, mirroring IRremoteESP8266's raw-data + unit-test workflow. `[IRREMOTE-ESP]` `[UNITTEST]`
- **On-device integration logs:** log command lifecycle transitions, RMT buffer/start timing, ESP-NOW peer/channel, send callback status, seq/ack stats, retry counts. `[RMT]` `[ESP-NOW]`
- **Wi-Fi coexistence tests:** run web UI + STA connected + ESP-NOW traffic while sending IR to catch latency/loss regressions. `[WIFI-PS]` `[COEXIST]`

---

## 5) Recommended baseline for this project

*Project-specific recommendations tailored to ESP32-WROOM-32, ESP-IDF v6.x C++, RMT TX on GPIO4, Wi-Fi STA web UI, Yamaha RX-V867 NEC anchor, planned IR RX learning + ESP-NOW.*

### A. IR TX (keep and harden current working path)
1. Keep **RMT TX on GPIO4** as the IR output baseline; preserve Yamaha Volume Up. `[GPIO]`
2. Use ESP-IDF v6 RMT TX driver (`rmt_new_tx_channel`, `rmt_new_copy_encoder`/`rmt_new_bytes_encoder`, `rmt_apply_carrier`, `rmt_transmit`) with **1 MHz resolution**. `[RMT]` `[RMT-EX-SRC]`
3. Default NEC carrier: **38 kHz, 33% duty**, `polarity_active_low = false`, `always_on = false`; make configurable per device profile. `[RMT]` `[NEC]` `[RMT-EX-SRC]`
4. Model Yamaha NEC as a device profile (protocol=NEC, address/command, repeat rule) rather than hardcoded web-handler logic. `[NEC]`
5. Implement lifecycle states for IR sends: `accepted → dispatched → transmitted/failed` (never claim `device_confirmed` for IR).
6. For hold-to-repeat (future volume hold): NEC repeat code every **110 ms** (9 ms + 2.25 ms + 560 µs), with start/stop repeat from the command/activity layer. `[NEC]`
7. Hardware: GPIO4 drives the IR LED through transistor/MOSFET + resistor, not GPIO direct drive (`Inference`; validate current/range on hardware).

### B. IR RX learning (next capability)
1. Add a **separate RMT RX channel** (GPIO TBD in `docs/HARDWARE_CONTEXT.md`; do not treat a pin as final without board confirmation). `[RMT]` `[GPIO]`
2. Start with a **3.3 V demodulated 38 kHz receiver** (TSOP38xx-class preferred over generic clones). `[ADAFRUIT-IR]`
3. Use the official example pattern: RX callback → queue → parser task; `signal_range_min_ns = 1250`, `signal_range_max_ns = 12000000` starting values, ±200 µs decode tolerance. `[RMT-EX-SRC]`
4. Learning pipeline: capture raw RMT symbols → attempt NEC decode → store raw capture fallback → save as versioned record with carrier/protocol metadata. `[RMT-EX-SRC]` `[IRREMOTE-ESP]` `[NEC]`
5. Storage baseline: **NVS** for profiles and small learned records; abstract behind `CodeStore` for later LittleFS/SPIFFS migration. `[NVS]` `[STORAGE]` `[LITTLEFS-EX]` `[SPIFFS]`
6. Add a debug endpoint/log mode to dump captured symbols/timings for calibration. `[RMT-EX-SRC]`

### C. ESP-NOW (secondary control transport)
1. Use ESP-NOW alongside Wi-Fi STA web UI; start Wi-Fi before `esp_now_init()`. `[ESP-NOW]`
2. Use peer `channel = 0` under STA to follow the current channel; track channel on reconnect/roam. `[ESP-NOW]` `[WIFI-PS]`
3. Keep payloads ≤ 250 bytes for v1.0 compatibility; use tiny command frames (version/type/seq/command/payload/crc). `[ESP-NOW]`
4. Implement **app-level ACK + bounded retries + seq dedupe**; wait for the previous send callback before sending the next frame. `[ESP-NOW]`
5. Set explicit PMK/LMK during pairing; no default keys or broadcast encryption assumptions. `[ESP-NOW]`
6. Keep callbacks lightweight (post to queue); call `esp_now_set_peer_rate_config()` after `esp_wifi_start()` and `esp_now_add_peer()`. `[ESP-NOW]`
7. Expect coexistence latency with Wi-Fi STA/web UI; evaluate `WIFI_PS_MIN_MODEM`/`WIFI_PS_NONE` and same-AP connectionless wake-window alignment as tested tradeoffs. `[WIFI-PS]` `[COEXIST]`

### D. Architecture/implementation guardrails
- Preserve modular boundaries in `AGENTS.md` / `universal_remote_spec.md`: sources express intent; Activity Manager orchestrates; Command Manager validates/dispatches; sinks translate logical commands to transport ops; drivers/codecs handle RMT/ESP-NOW/protocol details.
- Add a **protocol codec registry** (NEC first) and a **signal store** interface before adding more devices/transports. `[RMT]` `[NVS]`
- Keep Yamaha Volume Up as a regression test path for every refactor.
- Log lifecycle states and timing/debug metadata so "accepted vs transmitted vs acknowledged" is visible in UI/API responses. `[ESP-NOW]`

### E. Suggested incremental rollout
1. Harden IR TX: refactor current NEC send into protocol encoder + IR sink while preserving behavior. `[RMT-EX-SRC]`
2. Add IR RX capture: raw symbol dump + NEC decode (dev/debug only). `[RMT-EX-SRC]`
3. Add learned-code storage: versioned NVS schema + replay. `[NVS]`
4. Add ESP-NOW command transport: envelope, ACK/retry/dedupe, coexistence with STA web UI. `[ESP-NOW]` `[WIFI-PS]`
5. Add repeat/hold semantics: protocol-correct repeats and explicit command state machine. `[NEC]` `[RC5]` `[SIRC]`

---

## Citation gaps / needs hardware validation

Items below are **not citation-backed vendor facts** in this document. Treat them as `Inference` or open questions; resolve before encoding them as hard requirements.

1. **TSOP38xx-class receiver datasheet (supply voltage, output pull-up, AGC behavior, 3.3 V compatibility):** Adafruit's guide links a TSOP38238 PDF and describes a 3–5 V detector, but direct fetches of Vishay PDF URLs (doc 81732/81733/81734 variants) returned 404 and the Adafruit PDF could not be fetched by the web tool. Need the actual datasheet for the selected part and a measurement of its idle output voltage when powered at 3.3 V. `[ADAFRUIT-IR]`
2. **ESP32 GPIO absolute maximum voltage / safe Source/Sink current:** `[GPIO]` documents functions and drive-capability settings but is not an absolute-maximum-rating source; the ESP32 datasheet PDF was not machine-fetched. Verify 3.3 V tolerance and GPIO current limits from the official ESP32 datasheet before finalizing the LED driver/receiver interface.
3. **IR LED transistor/MOSFET drive component values and range:** no vendor transistor/MOSFET or IR LED datasheet was consulted; resistor/base-current/peak-current guidance here is `Inference`. Needs bench validation (logic analyzer + current measurement + range test against Yamaha RX-V867).
4. **Carrier frequency measurement with demodulated receivers:** `[ADAFRUIT-IR]` `[NEC]` `[RC5]` `[SIRC]` document carrier facts, but a demodulated receiver hides carrier; verifying whether a specific device uses 38 kHz vs 36/40 kHz requires raw-carrier capture hardware or an oscilloscope on the IR LED circuit.
5. **Yamaha RX-V867 exact NEC address/command and repeat behavior:** `[NEC]` documents generic NEC; the project's working `Volume Up` path is the anchor, but device-specific codes and hold-repeat behavior must be captured/verified from the original remote.
6. **Worst-case RMT TX start latency under Wi-Fi STA + ESP-NOW load:** `[RMT]` documents ISR queueing and encoder IRAM/cache-safety constraints, `[WIFI-PS]` `[COEXIST]` document RF time-slicing, but no on-device latency measurement exists for this board. Measure with a logic analyzer.
7. **ESP-NOW packet loss/retry tuning and DFS/TBTT wake-window sync on this AP:** `[WIFI-PS]` notes DFS affects ESP32 TBTT and same-AP alignment improves reception; actual AP DTIM/DFS and loss rate are untested.
8. **LittleFS/SPIFFS performance on this partition layout:** `[LITTLEFS-EX]` `[SPIFFS]` provide general characteristics; benchmark against the project's partition table before migrating large raw-capture libraries.
9. **Storage wear/endurance estimates:** `[NVS]` documents wear leveling and size limits but no project-specific write-cycle budget exists; validate if learned-code writes become frequent.

## Practical cautions / uncertainty notes
- **Carrier measurement:** demodulated receivers hide carrier; "learned 38 kHz" is an assumption unless using raw-carrier capture hardware. `[ADAFRUIT-IR]`
- **Protocol variants:** NEC/RC5/SIRC have vendor variants (e.g., extended NEC); validate against real captured frames from the original remote. `[NEC]` `[RC5]` `[SIRC]` `[IRREMOTE-ESP]`
- **ESP-NOW delivery semantics:** `ESP_NOW_SEND_SUCCESS` is MAC-layer success, not app processing. `[ESP-NOW]`
- **Wi-Fi coexistence:** channel/power-save settings affect ESP-NOW responsiveness; RMT waveform timing is hardware-driven once loaded, but TX start latency still needs hardware validation. `[RMT]` `[WIFI-PS]` `[COEXIST]`
- **Memory/IRAM constraints:** RMT encoders/callbacks have ISR/IRAM constraints; follow ESP-IDF guidance on `IRAM_ATTR`, cache-safe options, and SRAM-resident callback data. `[RMT]`

## Quick reference checklist
- [ ] RMT TX uses 1 µs ticks (1 MHz) for NEC `[RMT-EX-SRC]`
- [ ] Carrier configurable per device (default 38 kHz / 33%) `[RMT]` `[NEC]`
- [ ] IR LED driven by transistor/MOSFET, not GPIO directly (`Inference`; hardware-validated)
- [ ] NEC repeat code (9 ms / 2.25 ms / 560 µs) every 110 ms for hold actions `[NEC]`
- [ ] RMT RX uses ISR → queue → task parsing `[RMT]` `[RMT-EX-SRC]`
- [ ] RX min/max ranges tuned; tolerance-based decode validation `[RMT-EX-SRC]`
- [ ] Learned codes stored with `schema_version` + metadata `[NVS]` `[IRREMOTE-ESP]`
- [ ] Command lifecycle distinguishes accepted / dispatched / transmitted / acknowledged / device_confirmed
- [ ] ESP-NOW peers use `channel = 0` under STA; app-level ACK + retry + seq dedupe `[ESP-NOW]` `[WIFI-PS]`
- [ ] ESP-NOW payloads ≤ 250 B for v1.0 compatibility; callbacks post to queue `[ESP-NOW]`
- [ ] No protocol/hardware details in command sources or command manager
