#include "command_dispatch.h"

namespace
{
    struct RegistryEntry
    {
        DeviceId device;
        ICommandSink* sink;
    };

    // TODO(harsh): Replace fixed-size registry if device count or registration pattern outgrows this.
    constexpr size_t MAX_SINKS = 8;
    RegistryEntry registry[MAX_SINKS] = {};
    size_t registry_size = 0;
}

esp_err_t command_sink_register(DeviceId device, ICommandSink* sink)
{
    if (sink == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    for (size_t i = 0; i < registry_size; ++i)
    {
        if (registry[i].device == device)
        {
            registry[i].sink = sink;
            return ESP_OK;
        }
    }

    if (registry_size >= MAX_SINKS)
    {
        return ESP_ERR_NO_MEM;
    }

    registry[registry_size++] = {device, sink};
    return ESP_OK;
}

ICommandSink* command_sink_resolve(DeviceId device)
{
    for (size_t i = 0; i < registry_size; ++i)
    {
        if (registry[i].device == device)
        {
            return registry[i].sink;
        }
    }

    return nullptr;
}

void command_sink_registry_clear()
{
    for (size_t i = 0; i < registry_size; ++i)
    {
        registry[i] = {};
    }
    registry_size = 0;
}
