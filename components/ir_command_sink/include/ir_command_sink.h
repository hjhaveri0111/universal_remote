#pragma once

#include "command_dispatch.h"
#include "esp_err.h"

class IrCommandSink : public ICommandSink
{
public:
    esp_err_t execute(
        const CommandRequest& request,
        CommandResultStatus* status
    ) override;
};

IrCommandSink& ir_command_sink_get();
esp_err_t ir_command_sink_init();
