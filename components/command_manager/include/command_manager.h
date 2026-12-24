#pragma once

#include "command_dispatch.h"
#include "esp_err.h"

esp_err_t command_manager_parse(const char* command_name, DeviceCommand* command);
bool command_manager_is_supported(DeviceId device, DeviceCommand command);
esp_err_t command_manager_execute(
    const CommandRequest& request,
    CommandResultStatus* status
);
