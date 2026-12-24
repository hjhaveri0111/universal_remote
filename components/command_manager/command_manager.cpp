#include "command_manager.h"

#include <cstring>

#include "esp_log.h"
#include "ir_transmitter.h"

namespace
{
    constexpr char TAG[] = "command_manager";

    const char* command_name(DeviceCommand command)
    {
        switch (command)
        {
            case DeviceCommand::PowerOn:       return "power_on";
            case DeviceCommand::PowerOff:      return "power_off";
            case DeviceCommand::VolumeUp:      return "volume_up";
            case DeviceCommand::VolumeDown:    return "volume_down";
            case DeviceCommand::Mute:          return "mute";
            case DeviceCommand::ChannelUp:     return "channel_up";
            case DeviceCommand::ChannelDown:   return "channel_down";
            case DeviceCommand::NavigateUp:    return "navigate_up";
            case DeviceCommand::NavigateDown:  return "navigate_down";
            case DeviceCommand::NavigateLeft:  return "navigate_left";
            case DeviceCommand::NavigateRight: return "navigate_right";
            case DeviceCommand::Select:        return "select";
            case DeviceCommand::Back:          return "back";
        }

        return "unknown";
    }
}

esp_err_t command_manager_parse(
    const char* name,
    DeviceCommand* command
)
{
    if (name == nullptr || command == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    struct CommandName
    {
        const char* name;
        DeviceCommand command;
    };

    static constexpr CommandName commands[] = {
        {"power_on", DeviceCommand::PowerOn},
        {"power_off", DeviceCommand::PowerOff},
        {"volume_up", DeviceCommand::VolumeUp},
        {"volume_down", DeviceCommand::VolumeDown},
        {"mute", DeviceCommand::Mute},
        {"channel_up", DeviceCommand::ChannelUp},
        {"channel_down", DeviceCommand::ChannelDown},
        {"navigate_up", DeviceCommand::NavigateUp},
        {"navigate_down", DeviceCommand::NavigateDown},
        {"navigate_left", DeviceCommand::NavigateLeft},
        {"navigate_right", DeviceCommand::NavigateRight},
        {"select", DeviceCommand::Select},
        {"back", DeviceCommand::Back}
    };

    for (const CommandName& entry : commands)
    {
        if (std::strcmp(name, entry.name) == 0)
        {
            *command = entry.command;
            return ESP_OK;
        }
    }

    return ESP_ERR_NOT_SUPPORTED;
}

bool command_manager_is_supported(
    DeviceId device,
    DeviceCommand command
)
{
    switch (device)
    {
        case DeviceId::Television:
            switch (command)
            {
                case DeviceCommand::PowerOn:
                case DeviceCommand::PowerOff:
                case DeviceCommand::VolumeUp:
                case DeviceCommand::VolumeDown:
                case DeviceCommand::Mute:
                case DeviceCommand::ChannelUp:
                case DeviceCommand::ChannelDown:
                    return true;

                default:
                    return false;
            }

        case DeviceId::Receiver:
            switch (command)
            {
                case DeviceCommand::PowerOn:
                case DeviceCommand::PowerOff:
                case DeviceCommand::VolumeUp:
                case DeviceCommand::VolumeDown:
                case DeviceCommand::Mute:
                    return true;

                default:
                    return false;
            }

        case DeviceId::SetTopBox:
            switch (command)
            {
                case DeviceCommand::PowerOn:
                case DeviceCommand::PowerOff:
                case DeviceCommand::ChannelUp:
                case DeviceCommand::ChannelDown:
                case DeviceCommand::NavigateUp:
                case DeviceCommand::NavigateDown:
                case DeviceCommand::NavigateLeft:
                case DeviceCommand::NavigateRight:
                case DeviceCommand::Select:
                case DeviceCommand::Back:
                    return true;

                default:
                    return false;
            }
    }

    return false;
}

esp_err_t command_manager_execute(
    DeviceId device,
    DeviceCommand command
)
{
    const DeviceModel* model = device_manager_get_device(device);

    if (model == nullptr)
    {
        return ESP_ERR_NOT_FOUND;
    }

    if (!command_manager_is_supported(device, command))
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    ESP_LOGI(
        TAG,
        "Executing command '%s' for device '%s'",
        command_name(command),
        model->name.c_str()
    );

    // First implemented hardware route.
    if (device == DeviceId::Receiver &&
        command == DeviceCommand::VolumeUp)
    {
        return ir_transmitter_send_volume_up();
    }

    // Other commands have not been connected to a transport yet.
    ESP_LOGW(
        TAG,
        "No transport implementation for '%s' on device '%s'",
        command_name(command),
        model->name.c_str()
    );

    return ESP_ERR_NOT_SUPPORTED;
}
