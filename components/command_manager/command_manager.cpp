#include "command_manager.h"

#include <cstring>

#include "esp_log.h"

namespace
{
    constexpr char TAG[] = "command_manager";

    struct CommandName
    {
        const char* name;
        DeviceCommand command;
    };

    constexpr CommandName COMMANDS[] = {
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

    const char* command_name(DeviceCommand command)
    {
        for (const CommandName& entry : COMMANDS)
        {
            if (entry.command == command)
            {
                return entry.name;
            }
        }

        return "unknown";
    }

    const char* command_source_name(CommandSource source)
    {
        switch (source)
        {
            case CommandSource::WebServer: return "web_server";
            case CommandSource::PhysicalButton: return "physical_button";
            case CommandSource::Activity: return "activity";
        }

        return "unknown";
    }
}

esp_err_t command_manager_parse(const char* name, DeviceCommand* command)
{
    if (name == nullptr || command == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    for (const CommandName& entry : COMMANDS)
    {
        if (std::strcmp(name, entry.name) == 0)
        {
            *command = entry.command;
            return ESP_OK;
        }
    }

    return ESP_ERR_NOT_SUPPORTED;
}

bool command_manager_is_supported(DeviceId device, DeviceCommand command)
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
    const CommandRequest& request,
    CommandResultStatus* status
)
{
    if (status == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const DeviceModel* model = device_manager_get_device(request.device);
    if (model == nullptr)
    {
        return ESP_ERR_NOT_FOUND;
    }

    if (!command_manager_is_supported(request.device, request.command))
    {
        return ESP_ERR_NOT_SUPPORTED;
    }

    ICommandSink* sink = command_sink_resolve(request.device);
    if (sink == nullptr)
    {
        ESP_LOGW(TAG, "No sink registered for device '%s'", model->name.c_str());
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(
        TAG,
        "Dispatching command '%s' for device '%s' from source '%s'",
        command_name(request.command),
        model->name.c_str(),
        command_source_name(request.source)
    );

    const esp_err_t err = sink->execute(request, status);
    if (err == ESP_ERR_NOT_SUPPORTED)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return err;
}
