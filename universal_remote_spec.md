---
document_type: engineering_specification
last_updated: 2027-01-01
project: Universal Remote
source_of_truth: true
spec_version: 1.1
status: active_development
---

# Universal Remote --- Agent-Friendly Engineering Specification

## 0. Instructions for Engineering Agents

Treat this document as the current project source of truth.

### Required working style

-   Preserve modularity and separation of concerns.
-   Make incremental, reviewable changes. Do not replace or regenerate
    large portions of the project unless explicitly requested.
-   Preserve the currently working end-to-end Yamaha Volume Up path
    during refactoring.
-   Before editing, inspect the actual project files and current
    interfaces. Do not assume this document describes every
    implementation detail or that illustrative code is already present.
-   Explain architectural trade-offs and C++/ESP-IDF-specific behavior.
    The user is an experienced programmer learning C++ and ESP-IDF; do
    not explain basic programming concepts unnecessarily.
-   Prefer targeted patches and explicit file paths over large code
    dumps.
-   Build and test after meaningful changes. Give exact terminal
    commands.
-   Do not introduce an IDE or framework other than the existing VS
    Code + ESP-IDF workflow without asking.
-   Do not invent hardware capabilities, device protocols, command
    codes, or successful test results.

### Architecture rules

1.  Command sources submit logical requests; they do not implement
    device transports.
2.  The Activity Manager orchestrates activities made of individual
    device commands.
3.  The Command Manager validates and dispatches individual device
    commands.
4.  The Command Manager depends on an abstract sink contract, not
    concrete transport implementations.
5.  Device profiles contain device-specific command
    mappings/configuration.
6.  Sinks translate logical commands into transport-specific operations.
7.  Drivers implement hardware and low-level communication.
8.  Activity execution must use the Command Manager for every device
    command. Activities must not call sinks or drivers directly.
9.  Do not represent an activity such as `WatchTV` as a `DeviceCommand`.
10. Distinguish command acceptance, transmission, and confirmed device
    execution.

------------------------------------------------------------------------

# 1. Product Goal

Build a local-network universal remote inspired by Logitech Harmony. The
primary users are older adults, so the interface must be simple,
predictable, and accessible.

The initial interface is a locally hosted web application accessible
from a phone, tablet, or computer. Physical buttons are a planned
additional input source.

The system controls multiple entertainment devices individually and
through higher-level activities.

Examples of activities: - Watch TV - Listen to Music - Power Everything
Off

The system should hide device and protocol complexity from the user.

## 1.1 Core design principles

-   Modularity and low coupling.
-   Extensibility across devices, transports, protocols, and input
    sources.
-   Clear separation between logical intent, device-specific behavior,
    transport behavior, and hardware.
-   Reliable command sequencing and error handling.
-   Incremental implementation with tested vertical slices.
-   A simple user-facing experience.

------------------------------------------------------------------------

# 2. Current Hardware and Development Environment

## 2.1 Main development environment

-   MCU: ESP32-WROOM-32
-   Development board: ELEGOO ESP32 Dev Board, USB-C
-   Framework: ESP-IDF 6.1.1
-   Language: C++
-   IDE: Visual Studio Code
-   Host: macOS on Apple Silicon
-   Project directory: `~/Documents/Universal_Remote`
-   Serial device currently observed: `/dev/cu.usbserial-0001`

Typical commands:

``` bash
source ~/.espressif/v6.1.1/esp-idf/export.sh
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor
```

Exit the serial monitor with `Ctrl+]`.

## 2.2 ESP32 board roles

Three ESP32 boards are available.

  -----------------------------------------------------------------------
  Board                   Intended role           Status
  ----------------------- ----------------------- -----------------------
  ESP32 #1                Main controller, web    In use
                          server, command         
                          orchestration           

  ESP32 #2                Remote IR transmitter   Planned
                          node near equipment     

  ESP32 #3                Spare / future          Unassigned
                          expansion or learning   
                          experiments             
  -----------------------------------------------------------------------

The inter-board communication mechanism is undecided. ESP-NOW and Wi-Fi
are candidates. Do not commit to either without evaluating the eventual
requirements.

## 2.3 Current IR wiring

The current receiver and transmitter are connected to the main ESP32:

  Component                  GPIO
  --------------------- ---------
  IR receiver output      GPIO 23
  IR transmitter data     GPIO 21

Important: the receiver signal wire is on physical board pin D23, which
is GPIO23. Do not change this to GPIO27.

The IR receiver and transmitter have both been tested successfully.

------------------------------------------------------------------------

# 3. Target Devices and Known Capabilities

  ---------------------------------------------------------------------------
  Device ID      Device         Model          Transport       Status
  -------------- -------------- -------------- --------------- --------------
  `Receiver`     AV receiver    Yamaha RX-V867 IR              Volume Up
                                                               works
                                                               end-to-end

  `SetTopBox`    Set-top box    MAG555         Undetermined;   Research
                                               original remote required
                                               appears         
                                               wireless        

  `Television`   TV             Model not yet  IR expected     Not
                                recorded                       implemented
  ---------------------------------------------------------------------------

Do not assume the MAG555 protocol is Bluetooth until verified. Its
original remote appears to use a wireless mechanism and includes a
microphone/Google Assistant control.

## 3.1 Yamaha RX-V867 captured codes

Captured and retransmitted codes:

  Logical operation   32-bit code
  ------------------- --------------
  Volume Up           `0xE51A857A`
  Volume Down         `0xC8370D7A`
  Power Toggle        `0xD52A817E`

These are NEC-family / extended-NEC-style frames. The complete 32-bit
values must be preserved. Do not assume all commands share the same
address bytes.

Important semantic constraint: - `PowerToggle` is distinct from
`PowerOn` and `PowerOff`. - A toggle operation is not idempotent. - Do
not claim discrete Power On or Power Off support for the Yamaha unless
actual codes or a reliable state-based strategy are established.

The first successful vertical slice is:

`Web UI -> Web Server -> Command Manager -> IR transmitter -> Yamaha RX-V867`

The Yamaha physically responds to Volume Up.

------------------------------------------------------------------------

# 4. System Architecture

## 4.1 Conceptual architecture

``` text
COMMAND SOURCES
  - Web Server
  - Physical Button Manager
  - Future integrations
        |
        +------------------------------+
        |                              |
        v                              v
COMMAND MANAGER                 ACTIVITY MANAGER
Individual device command       Multi-device orchestration
        ^                              |
        |                              | submits individual
        |                              | CommandRequests
        +------------------------------+
                       |
                       v
                COMMAND MANAGER
                - Validate request
                - Resolve device
                - Resolve sink
                - Dispatch
                       |
                       v
                  SINK REGISTRY
                       |
           +-----------+-----------+
           |           |           |
           v           v           v
        IR Sink   Bluetooth Sink  Wi-Fi Sink
           |           |           |
           v           v           v
       IR Driver   BT Driver   Network Driver
           |           |           |
           +-----------+-----------+
                       |
                 PHYSICAL DEVICES

DEVICE MANAGER:
  Device identity, capabilities, model/configuration, transport assignment.

DEVICE PROFILES:
  Device-specific logical-command mappings and configuration.

PROTOCOL ENCODERS:
  Reusable protocol encoding/decoding, e.g. NEC waveform construction.
```

The Activity Manager and Command Manager are separate application-level
components. Both may be initiated by command sources: - A normal
device-control request goes to the Command Manager. - An activity
request goes to the Activity Manager.

The Activity Manager submits each constituent device command through the
Command Manager.

## 4.2 Command sources

Initial sources: - Web server. - Physical buttons (planned).

Responsibilities: - Interpret the input event. - Create a typed logical
request. - Submit either a device command or an activity request to the
appropriate manager.

Sources must not contain IR codes, Bluetooth packet construction, or
device-specific transport logic.

## 4.3 Command Manager

The Command Manager handles one logical device command at a time.

Responsibilities: 1. Validate the request and target device. 2. Verify
that the requested operation is supported/configured for that device. 3.
Resolve the appropriate sink based on device configuration. 4. Dispatch
the request through the common sink interface. 5. Return an execution
result.

The Command Manager must not: - Generate IR waveforms. - Implement
Bluetooth or Wi-Fi protocols. - Contain Yamaha-specific command codes. -
Directly manipulate transport hardware. - Orchestrate multi-device
activity sequences.

The Command Manager must not depend directly on concrete sink classes.
It should use an abstract interface and a registry/resolver.

## 4.4 Command request model

Use a typed request rather than passing unrelated primitive arguments.

Illustrative initial model:

``` cpp
enum class CommandSource
{
    WebServer,
    PhysicalButton,
    Activity
};

struct CommandRequest
{
    CommandSource source;
    DeviceId device;
    DeviceCommand command;
};
```

`Activity` is included as a source so downstream code can distinguish
commands initiated by an activity from direct user input. If richer
traceability is needed later, add an activity identifier or request
metadata without coupling sinks to the Activity Manager.

Avoid passing unnecessary context. Add fields only when there is a
concrete use case.

## 4.5 Unified sink interface

Every transport sink implements the same contract.

Illustrative interface:

``` cpp
class ICommandSink
{
public:
    virtual ~ICommandSink() = default;

    virtual esp_err_t execute(
        const CommandRequest& request
    ) = 0;
};
```

Candidate implementations: - `IrSink` - `BluetoothSink` - `WifiSink`

The interface may evolve to support asynchronous operations and richer
result types. Do not prematurely introduce a complex framework. Preserve
a clear contract for accepted, failed, and completed operations.

## 4.6 Sink registry and transport selection

The Command Manager resolves the appropriate sink through a registry or
equivalent abstraction.

Conceptual example:

``` cpp
ICommandSink* sink = sink_registry_get(device);

if (sink == nullptr)
{
    return ESP_ERR_NOT_SUPPORTED;
}

return sink->execute(request);
```

This is illustrative, not a required exact API.

Initially, a device may have one configured transport. If a device can
use multiple transports, transport assignment/configuration must
determine routing. Do not assume device identity always uniquely
determines transport.

## 4.7 Device Manager

Owns: - Device identifiers and names. - Model information. - Supported
logical commands/capabilities. - Device configuration. - Transport
assignment or a reference to transport configuration. - Device profile
association.

Does not: - Execute commands. - Select protocol waveforms. - Send
packets or signals. - Own activity sequencing.

Keep device metadata and device-specific command mappings conceptually
separate from low-level transport drivers.

------------------------------------------------------------------------

# 5. Activities

## 5.1 Activity concept

An activity is a named, higher-level operation that orchestrates
multiple logical device commands.

Examples: - `WatchTV` - `ListenToMusic` - `PowerEverythingOff`

An activity is not a `DeviceCommand`. Do not add activity names to the
device command enum.

A user may initiate an activity from the web UI or a physical button.
The Activity Manager owns the activity definition and execution
lifecycle.

## 5.2 Activity Manager responsibilities

The Activity Manager owns: - Activity definitions and identifiers. -
Ordered activity steps. - Per-step delays and sequencing. - Starting,
cancelling, and tracking activity execution. - Activity-level status and
failure reporting. - Any activity-specific orchestration policy.

The Activity Manager does not: - Send IR/Bluetooth/Wi-Fi signals. - Call
sinks or drivers directly. - Duplicate device command validation. -
Bypass the Command Manager. - Contain device protocol codes.

For every device operation, it creates/submits a `CommandRequest`
through the Command Manager.

## 5.3 Activity request path

``` text
User selects "Watch TV"
        |
        v
Web Server / Button Manager
        |
        v
Activity Manager
        |
        +--> Command Manager: Television.PowerOn
        |
        +--> Delay (if configured)
        |
        +--> Command Manager: Receiver.PowerOn
        |
        +--> Delay (if configured)
        |
        +--> Command Manager: Receiver.SelectInput
        |
        +--> Command Manager: SetTopBox.PowerOn
        |
        v
Activity Manager reports final activity status
```

The Activity Manager knows the logical steps and their order. It does
not need to know which sink or protocol each device uses.

## 5.4 Activity data model

Use a declarative activity definition rather than hardcoding each
activity as a large collection of conditionals.

Illustrative starting point:

``` cpp
struct ActivityStep
{
    DeviceId device;
    DeviceCommand command;
    uint32_t delay_after_ms;
};

struct Activity
{
    ActivityId id;
    const char* name;
    std::vector<ActivityStep> steps;
};
```

This is a conceptual model. Adapt to ESP-IDF memory constraints and the
project's existing C++ conventions. Static/constexpr definitions may be
preferable to dynamic allocation for fixed activity definitions.

Potential future step types include: - Device command. - Delay. -
Conditional step. - Parallel group.

Do not implement conditional or parallel execution until a real activity
requires it. The initial implementation should support sequential
commands and delays.

## 5.5 Example: Watch TV

Illustrative sequence; exact inputs and power behavior must be verified
for each device:

1.  Television: Power On.
2.  Wait for configured delay.
3.  Receiver: Power On or appropriate power operation.
4.  Wait for configured delay.
5.  Receiver: Select the input connected to the MAG555.
6.  Set-top box: Power On.

The exact command model must support input selection. Do not hardcode
`InputHDMI1` into the general command enum unless that is the chosen
model. Prefer a generic input-selection command with a typed input
identifier or appropriate command parameters if multiple inputs are
needed.

## 5.6 Example: Listen to Music

Illustrative sequence: 1. Receiver: Power On. 2. Wait if needed. 3.
Receiver: Select the appropriate music input.

Additional devices may be included once their behavior is known.

## 5.7 Example: Power Everything Off

The activity should issue the appropriate power operation for each
device.

Do not assume every device has a discrete `PowerOff` command. Some may
expose only `PowerToggle`, and some may not expose a usable power
operation.

Power state is not known merely because a command was transmitted. Until
reliable state tracking or acknowledgements exist, do not make unsafe
assumptions about whether toggling will turn a device off.

## 5.8 Delays and sequencing

Some devices need time to start before accepting subsequent commands.

Each activity step should be able to specify a delay after execution.
The Activity Manager owns timing and sequencing; sinks/drivers should
not embed activity-specific delays.

Initial behavior: - Sequential execution. - Optional per-step delay. -
Stop or fail according to a documented initial failure policy. - Report
which step failed.

Do not block an HTTP server task or an input callback while a long
activity runs. Use an appropriate FreeRTOS task or asynchronous
execution model when implementing activity execution.

## 5.9 Activity lifecycle and errors

Define activity-level states:

  State       Meaning
  ----------- ----------------------------------
  Idle        No activity executing
  Running     Steps are being processed
  Completed   All steps completed successfully
  Failed      A step failed
  Cancelled   Execution was cancelled

The Activity Manager should retain enough execution context to report: -
Activity ID. - Current step. - Completed steps. - Failure step and
error. - Final state.

A failed activity may have partially changed device state. Do not claim
automatic rollback. Recovery/compensation behavior is a future design
decision.

Retries, cancellation semantics, and recovery from partial execution
should be designed before they are relied upon in user-facing workflows.

## 5.10 Activity versus direct device commands

Keep two distinct request types/paths:

-   Direct device command: source -\> Command Manager -\> sink.
-   Activity request: source -\> Activity Manager -\> Command Manager
    -\> sink(s).

The Activity Manager should not be inserted into every direct command.
The Command Manager should not become an activity orchestrator.

------------------------------------------------------------------------

# 6. Device Profiles, Sinks, Protocols, and Drivers

Maintain four distinct concepts:

## 6.1 Device profile

Contains device-specific information: - Supported logical commands. -
Command-to-protocol-code mappings. - Input identifiers/mappings where
relevant. - Device-specific configuration.

Example Yamaha profile:

  Logical command   IR code
  ----------------- --------------
  Volume Up         `0xE51A857A`
  Volume Down       `0xC8370D7A`
  Power Toggle      `0xD52A817E`

## 6.2 Sink

Owns transport-level execution for a family of devices.

Example `IrSink`: 1. Receives `CommandRequest`. 2. Resolves the target
device profile. 3. Finds the IR operation for the logical command. 4.
Calls the appropriate protocol encoder. 5. Submits the encoded frame to
the IR driver.

The IR sink should not contain Yamaha-specific codes or low-level RMT
setup.

## 6.3 Protocol encoder

Implements reusable protocol framing/encoding.

Initial target: - NEC-family frame generation. - Leader mark/space. -
Data bit timing and bit order. - Final mark. - Carrier configuration
where appropriate.

The encoder should not own device identity or activity behavior.

## 6.4 Driver

Owns hardware and low-level communication APIs.

IR driver responsibilities: - Configure ESP-IDF RMT TX. - Configure
carrier frequency/duty cycle. - Transmit encoded symbols. - Report
transmission errors/completion.

Keep protocol generation separate from the RMT hardware driver where
practical.

------------------------------------------------------------------------

# 7. Logical Command Model

Initial command concepts:

``` cpp
enum class DeviceCommand
{
    PowerOn,
    PowerOff,
    PowerToggle,

    VolumeUp,
    VolumeDown,
    Mute,

    ChannelUp,
    ChannelDown,

    NavigateUp,
    NavigateDown,
    NavigateLeft,
    NavigateRight,

    Select,
    Back,

    // Input selection requires a typed parameter/model.
};
```

This is a logical command vocabulary, not a guarantee that every device
supports every command.

Requirements: - Device capabilities determine supported operations. -
Distinguish logical support from implemented profile mappings. -
Distinguish configured mappings from verified transport behavior. - Use
typed parameters for operations such as selecting among multiple
inputs. - Avoid using device-specific enum values in a global command
enum where a parameterized command is more appropriate. - Preserve
toggle semantics.

------------------------------------------------------------------------

# 8. Web Interface

The ESP32 hosts a local web application.

Initial capabilities: - Display devices. - Display controls for
supported commands. - Submit logical device commands. - Display
connectivity status.

Planned: - Activity buttons. - Activity execution status. -
Physical-button support. - Device and activity configuration, if needed.

The frontend must not know IR codes, Bluetooth packets, or protocol
timings. The web server should translate HTTP input into typed requests
and submit them to the appropriate manager.

The web server should not directly call a transport driver.

------------------------------------------------------------------------

# 9. Execution Semantics and Reliability

Do not conflate these outcomes:

1.  Request accepted by application validation.
2.  Request dispatched to a sink.
3.  Transport operation completed.
4.  Target device confirmed execution.

For IR, transmission completion does not prove that the target device
received or acted on the signal.

Future status model may include: - Accepted - Pending - Transmitted -
Confirmed - Failed

The initial implementation uses `esp_err_t`; `ESP_OK` means:
- `ir_transmitter_send_nec()` (and wrappers): RMT transmission completed
  (`rmt_tx_wait_all_done` succeeded), not device receipt.
- `ICommandSink::execute()`: the sink's transport operation completed as
  reported via `CommandResultStatus` (`Transmitted` or `Dispatched`), not
  device execution.
- `command_manager_execute()`: request validated, sink resolved, and the
  sink returned `ESP_OK`.

For activities, a successful activity means all configured steps reached
their defined success condition. Unless device acknowledgements exist,
describe this as successful command dispatch/transmission rather than
confirmed physical device state.

------------------------------------------------------------------------

# 10. Current Project Structure

Known current structure:

``` text
Universal_Remote/
├── CMakeLists.txt
├── main/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── idf_component.yml
└── components/
    ├── wifi_manager/
    ├── web_server/
    │   └── www/
    │       ├── index.html
    │       ├── style.css
    │       └── app.js
    ├── device_manager/
    ├── command_manager/
    ├── ir_receiver/
    └── ir_transmitter/
```

Inspect actual files before making changes. The structure above is a
known snapshot and may have evolved.

## 10.1 Intended future organization

``` text
components/
├── wifi_manager/
├── web_server/
├── button_manager/
├── device_manager/
├── command_manager/
├── activity_manager/
├── command_sink/             # Shared sink interface/registry if useful
├── sinks/
│   ├── ir/
│   │   ├── ir_sink.*
│   │   └── profiles/
│   │       ├── yamaha_rx_v867.*
│   │       └── television_*.*
│   ├── bluetooth/
│   │   └── bluetooth_sink.*
│   └── wifi/
│       └── wifi_sink.*
├── protocols/
│   └── ir/
│       └── nec_protocol.*
└── drivers/
    ├── ir/
    └── bluetooth/
```

This is a logical target, not a mandate to create empty components
immediately. Component boundaries should follow actual ownership and
dependency direction. Avoid excessive fragmentation.

------------------------------------------------------------------------

# 11. Implementation Status

## 11.1 Completed and verified

-   ESP-IDF 6.1.1 environment configured.
-   ESP32 project builds.
-   Wi-Fi manager implemented.
-   Local web server implemented.
-   Frontend controls implemented.
-   Device Manager created.
-   Command Manager created.
-   IR receiver working on GPIO23.
-   IR transmitter working on GPIO21.
-   Yamaha IR commands captured.
-   NEC-family waveform generation implemented.
-   Transmitted IR frame verified using receiver capture.
-   Yamaha Volume Up works from the web UI end-to-end.

## 11.2 Existing implementation that needs architectural refactoring

The current Command Manager has direct knowledge of the IR transmitter
for the Yamaha Volume Up route. This is a working vertical slice, but it
is not the desired final dependency structure.

Refactor it behind `ICommandSink` without breaking behavior.

## 11.3 Not implemented

-   Unified `ICommandSink` abstraction.
-   `CommandRequest` as the common dispatch model.
-   Sink registry/resolver.
-   `IrSink`.
-   Device-profile abstraction.
-   Reusable NEC encoder separated from hardware driver.
-   Yamaha Volume Down and Power Toggle through the application
    pipeline.
-   Television profile.
-   MAG555 protocol and sink.
-   Physical button manager.
-   Activity Manager and activity definitions.
-   Activity sequencing/delays/status.
-   Second ESP32 transmitter node and inter-board communication.

------------------------------------------------------------------------

# 12. Roadmap and Acceptance Criteria

## Phase 1 --- Command abstraction and IR sink

1.  Inspect current component interfaces and dependencies.
2.  Introduce `CommandSource` and `CommandRequest`.
3.  Introduce `ICommandSink`.
4.  Implement a minimal sink registry/resolver.
5.  Implement `IrSink`.
6.  Move Yamaha Volume Up dispatch behind `IrSink`.
7.  Remove direct IR transmitter dependency from Command Manager.
8.  Verify the existing web UI Volume Up path still works.

Acceptance: - Web UI Volume Up still controls the Yamaha. - Command
Manager contains no IR protocol or hardware details. - Sink selection is
abstracted.

## Phase 2 --- IR profiles and additional commands

1.  Extract reusable NEC encoding.
2.  Create Yamaha RX-V867 profile.
3.  Add Volume Down.
4.  Add Power Toggle as a distinct command.
5.  Test each command independently.

Acceptance: - All three captured Yamaha commands work through the same
IR sink and protocol implementation. - Device-specific codes are outside
the IR driver and Command Manager.

## Phase 3 --- Device support

1.  Identify television model.
2.  Establish television command mappings.
3.  Add television profile.
4.  Investigate MAG555 wireless protocol.
5.  Implement the required MAG555 transport only after verification.

Acceptance: - Initial target devices have explicit, verified
capability/profile definitions. - Each device command uses the common
Command Manager and sink path.

## Phase 4 --- Physical input

1.  Implement Button Manager.
2.  Convert physical presses into `CommandRequest` objects.
3.  Route them through the Command Manager.

Acceptance: - Web and physical input share the same device-command
execution pipeline.

## Phase 5 --- Activities

1.  Define `ActivityId` separately from `DeviceCommand`.
2.  Define activity and activity-step models.
3.  Implement Activity Manager.
4.  Make activity steps submit commands through Command Manager.
5.  Support sequential execution and per-step delays.
6.  Run activities outside HTTP request callbacks / latency-sensitive
    input callbacks.
7.  Expose activity start and status through the web interface.
8.  Define failure and cancellation behavior.

Acceptance: - A `Watch TV` activity can execute a configured sequence
across multiple devices. - Every device operation passes through Command
Manager. - Activity Manager does not know about sinks, protocols, or
drivers. - Activity execution reports progress and failures without
claiming unverified device state.

## Phase 6 --- Distributed IR node

1.  Choose inter-board communication mechanism based on requirements.
2.  Implement main-controller to IR-node command transport.
3.  Move IR transmission to ESP32 #2.
4.  Route commands to the correct node.
5.  Test reliability and physical coverage.

Acceptance: - Main controller can reliably control devices outside its
direct IR line of sight.

------------------------------------------------------------------------

# 13. Explicitly Deferred

Do not implement unless requested or justified by a concrete
requirement: - IR learning/capture user interface. - Automatic protocol
detection. - Dynamic device-profile authoring. - Cloud connectivity or
internet-based remote access. - Voice control. - Complex automation
rules. - Advanced state synchronization. - Conditional/parallel activity
execution. - Automatic rollback or compensation for partially completed
activities.

IR capture is intentionally deferred. Known Yamaha codes are sufficient
for the current implementation work.

------------------------------------------------------------------------

# 14. Decisions Still Open

Do not silently invent answers to these questions:

1.  How will the main ESP32 communicate with the remote IR ESP32?
2.  What exact protocol controls the MAG555?
3.  What is the television model and its command set?
4.  How should device input selection be represented (typed input
    parameter, profile-specific identifier, or another model)?
5.  Should sink resolution be based only on device transport
    configuration, or should it support per-command transport selection?
6.  What should activity failure policy be: stop immediately, continue
    independent steps, or support configurable policies?
7.  What cancellation behavior is required for an activity already in
    progress?
8.  Which devices can provide acknowledgements or reliable state
    feedback?

Resolve these decisions when the relevant implementation milestone is
reached.

------------------------------------------------------------------------

# 15. Definition of Architectural Success

The design is successful when:

-   A new IR-controlled device can be added primarily through a device
    profile.
-   A new IR protocol can be added without changing Command Manager.
-   A new transport can be added by implementing a sink and driver.
-   A new command source can be added without changing sink
    implementations.
-   A new activity can be added through an activity definition rather
    than transport-specific code.
-   Activities and direct device controls share the same command
    execution path.
-   A device can be moved to another ESP32 node without changing its
    logical command definitions.
-   Existing working behavior remains testable throughout refactoring.

## Core invariant

**The system separates intent from execution:**

-   Sources express user input.
-   Activities orchestrate multi-device intent.
-   Command Manager validates and dispatches individual device commands.
-   Device Manager owns device definitions and capabilities.
-   Profiles describe device-specific operations.
-   Sinks implement transport-level execution.
-   Protocol encoders format communication.
-   Drivers operate hardware.

No layer should take ownership of responsibilities assigned to another
layer without an explicit architectural decision.
