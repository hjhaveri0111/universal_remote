#include "device_manager.h"

namespace
{
    const std::array<DeviceModel, 3> devices = {{
        {DeviceId::Television, DeviceType::Tv, "TV"},
        {DeviceId::Receiver, DeviceType::AudioReceiver, "Yamaha RX-V867"},
        {DeviceId::SetTopBox, DeviceType::SetTopBox, "MAG555"}
    }};
}

cJSON* DeviceModel::toJson() const
{
    cJSON* json = cJSON_CreateObject();

    if (json == nullptr)
    {
        return nullptr;
    }

    cJSON_AddNumberToObject(
        json,
        "id",
        static_cast<int>(id)
    );

    cJSON_AddStringToObject(
        json,
        "name",
        name.c_str()
    );

    return json;
}

cJSON* device_manager_get_devices_json()
{
    cJSON* devices_json = cJSON_CreateArray();

    if (devices_json == nullptr)
    {
        return nullptr;
    }

    for (const DeviceModel& device : device_manager_get_devices())
    {
        cJSON* device_json = device.toJson();

        if (device_json == nullptr ||
            !cJSON_AddItemToArray(devices_json, device_json))
        {
            cJSON_Delete(device_json);
            cJSON_Delete(devices_json);
            return nullptr;
        }
    }

    return devices_json;
}

const std::array<DeviceModel, 3>& device_manager_get_devices()
{
    return devices;
}

const DeviceModel* device_manager_get_device(DeviceId id)
{
    for(const DeviceModel &device: devices) {
        if (device.id == id) {
            return &device;
        };
    }

    return nullptr;
}