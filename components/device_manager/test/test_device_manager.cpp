#include "unity.h"
#include "device_manager.h"

TEST_CASE("Television can be retrieved", "[device_manager]")
{
    const DeviceModel* device =
        device_manager_get_device(DeviceId::Television);

    TEST_ASSERT_NOT_NULL(device);
    TEST_ASSERT_EQUAL_STRING("TV", device->name.c_str());
    TEST_ASSERT_EQUAL(DeviceType::Tv, device->type);
}

TEST_CASE("Receiver can be retrieved", "[device_manager]")
{
    const DeviceModel* device =
        device_manager_get_device(DeviceId::Receiver);
    TEST_ASSERT_NOT_NULL(device);
    TEST_ASSERT_EQUAL_STRING("Yamaha RX-V867", device->name.c_str());
    TEST_ASSERT_EQUAL(DeviceType::Receiver, device->type);
}

TEST_CASE("Set Top Box can be retrieved", "[device_manager]")
{
    const DeviceModel* device =
        device_manager_get_device(DeviceId::SetTopBox);
    TEST_ASSERT_NOT_NULL(device);
    TEST_ASSERT_EQUAL_STRING("MAG555", device->name.c_str());
    TEST_ASSERT_EQUAL(DeviceType::SetTopBox, device->type);
}

TEST_CASE("Invalid device id returns nullptr", "[device_manager]")
{
    const DeviceModel* device =
        device_manager_get_device(static_cast<DeviceId(999));
    
    TEST_ASSERT_NULL(device)
}