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
    virtual esp_err_t execute(
        const CommandRequest& request,
        CommandResultStatus* status
    ) = 0;
};

esp_err_t command_sink_register(DeviceId device, ICommandSink* sink);
ICommandSink* command_sink_resolve(DeviceId device);
void command_sink_registry_clear();
