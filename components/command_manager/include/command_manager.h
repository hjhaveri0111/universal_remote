#pragma once

#include "device_manager.h"
#include "esp_err.h"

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

// Converts an API command name (for example, "volume_up") to a typed command.
esp_err_t command_manager_parse(
    const char* command_name,
    DeviceCommand* command
);

// Returns true only when the device exists and supports the command.
bool command_manager_is_supported(
    DeviceId device,
    DeviceCommand command
);

// Validates and accepts a command. Hardware transport is intentionally not
// implemented yet; accepted commands are logged for this milestone.
esp_err_t command_manager_execute(
    DeviceId device,
    DeviceCommand command
);
