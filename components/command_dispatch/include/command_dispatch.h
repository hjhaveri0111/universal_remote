#pragma once

#include "device_manager.h"
#include "esp_err.h"

enum class CommandSource
{
    WebServer,
    PhysicalButton,
    Activity
};

enum class DeviceCommand
{
    PowerOn,
    PowerOff,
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
    Back
};

struct CommandRequest
{
    CommandSource source;
    DeviceId device;
    DeviceCommand command;
};

enum class CommandResultStatus
{
    Dispatched,
    Transmitted
};

class ICommandSink
{
public:
    virtual ~ICommandSink() = default;
    // ESP_OK means the transport operation completed as reported via status;
    // it never means the target device received or executed the command.
    virtual esp_err_t execute(
        const CommandRequest& request,
        CommandResultStatus* status
    ) = 0;
};

// Register sinks during startup before command sources become active.
// These functions are task-context only (mutex-backed); do not call from ISRs.
// Registration and resolution are mutex-protected for safety if a source
// queries concurrently.
esp_err_t command_sink_register(DeviceId device, ICommandSink* sink);
ICommandSink* command_sink_resolve(DeviceId device);
void command_sink_registry_clear();
