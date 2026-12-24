#pragma once
#include <string>
#include <array>

#include "cJSON.h"

enum class DeviceId
{
    Television,
    Receiver,
    SetTopBox
};

enum class DeviceType
{
    Tv,
    AudioReceiver,
    SetTopBox
};

struct DeviceModel
{
    DeviceId id;
    DeviceType type;
    std::string name;

    cJSON* toJson() const;
};

const std::array<DeviceModel, 3>& device_manager_get_devices();

cJSON* device_manager_get_devices_json();

const DeviceModel* device_manager_get_device(DeviceId id);