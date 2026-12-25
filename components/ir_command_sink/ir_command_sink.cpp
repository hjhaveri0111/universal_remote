#include "ir_command_sink.h"

#include "esp_log.h"
#include "ir_transmitter.h"

namespace
{
    constexpr char TAG[] = "ir_command_sink";
    IrCommandSink sink;
}

IrCommandSink& ir_command_sink_get()
{
    return sink;
}

esp_err_t IrCommandSink::execute(
    const CommandRequest& request,
    CommandResultStatus* status
)
{
    if (status == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (request.device == DeviceId::Receiver &&
        request.command == DeviceCommand::VolumeUp)
    {
        const esp_err_t err = ir_transmitter_send_volume_up();
        if (err == ESP_OK)
        {
            *status = CommandResultStatus::Transmitted;
        }
        return err;
    }

    ESP_LOGW(
        TAG,
        "No IR mapping for device %d command %d",
        static_cast<int>(request.device),
        static_cast<int>(request.command)
    );
    return ESP_ERR_NOT_SUPPORTED;
}

esp_err_t ir_command_sink_init()
{
    return command_sink_register(DeviceId::Receiver, &sink);
}
