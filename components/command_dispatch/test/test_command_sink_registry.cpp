#include "unity.h"

#include "command_dispatch.h"

namespace
{
    class FakeSink : public ICommandSink
    {
    public:
        esp_err_t execute_result = ESP_OK;
        CommandResultStatus result_status = CommandResultStatus::Dispatched;
        int call_count = 0;

        esp_err_t execute(
            const CommandRequest& request,
            CommandResultStatus* status
        ) override
        {
            (void)request;
            ++call_count;
            if (status != nullptr)
            {
                *status = result_status;
            }
            return execute_result;
        }
    };
}

TEST_CASE("command sink registry resolves registered sink", "[command_dispatch]")
{
    command_sink_registry_clear();
    FakeSink sink;

    TEST_ASSERT_EQUAL(ESP_OK, command_sink_register(DeviceId::Receiver, &sink));
    TEST_ASSERT_EQUAL_PTR(&sink, command_sink_resolve(DeviceId::Receiver));
}

TEST_CASE("command sink registry returns null for unknown device", "[command_dispatch]")
{
    command_sink_registry_clear();

    TEST_ASSERT_NULL(command_sink_resolve(DeviceId::Television));
}

TEST_CASE("command sink registry replaces existing mapping", "[command_dispatch]")
{
    command_sink_registry_clear();
    FakeSink first;
    FakeSink second;

    TEST_ASSERT_EQUAL(ESP_OK, command_sink_register(DeviceId::Receiver, &first));
    TEST_ASSERT_EQUAL(ESP_OK, command_sink_register(DeviceId::Receiver, &second));
    TEST_ASSERT_EQUAL_PTR(&second, command_sink_resolve(DeviceId::Receiver));
}

TEST_CASE("command sink registry rejects null sink and unknown device", "[command_dispatch]")
{
    command_sink_registry_clear();
    FakeSink sink;

    TEST_ASSERT_EQUAL(
        ESP_ERR_INVALID_ARG,
        command_sink_register(DeviceId::Receiver, nullptr)
    );
    TEST_ASSERT_EQUAL(
        ESP_ERR_INVALID_ARG,
        command_sink_register(static_cast<DeviceId>(99), &sink)
    );
    TEST_ASSERT_NULL(command_sink_resolve(static_cast<DeviceId>(99)));
}
