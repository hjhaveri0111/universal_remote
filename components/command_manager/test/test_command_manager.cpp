#include "unity.h"

#include "command_manager.h"

namespace
{
    class RecordingSink : public ICommandSink
    {
    public:
        esp_err_t execute_result = ESP_OK;
        CommandResultStatus result_status = CommandResultStatus::Transmitted;
        int call_count = 0;
        CommandRequest last_request = {};

        esp_err_t execute(
            const CommandRequest& request,
            CommandResultStatus* status
        ) override
        {
            ++call_count;
            last_request = request;
            if (status != nullptr)
            {
                *status = result_status;
            }
            return execute_result;
        }
    };
}

TEST_CASE("command_manager_parse parses known command", "[command_manager]")
{
    DeviceCommand command = DeviceCommand::PowerOn;

    TEST_ASSERT_EQUAL(ESP_OK, command_manager_parse("volume_up", &command));
    TEST_ASSERT_EQUAL(DeviceCommand::VolumeUp, command);
}

TEST_CASE("command_manager_parse rejects unknown command", "[command_manager]")
{
    DeviceCommand command = DeviceCommand::PowerOn;

    TEST_ASSERT_EQUAL(ESP_ERR_NOT_SUPPORTED, command_manager_parse("nope", &command));
}

TEST_CASE("command_manager_execute dispatches to resolved sink", "[command_manager]")
{
    command_sink_registry_clear();
    RecordingSink sink;
    TEST_ASSERT_EQUAL(ESP_OK, command_sink_register(DeviceId::Receiver, &sink));

    CommandRequest request = {
        .source = CommandSource::WebServer,
        .device = DeviceId::Receiver,
        .command = DeviceCommand::VolumeUp
    };
    CommandResultStatus status = CommandResultStatus::Dispatched;

    TEST_ASSERT_EQUAL(ESP_OK, command_manager_execute(request, &status));
    TEST_ASSERT_EQUAL(1, sink.call_count);
    TEST_ASSERT_EQUAL(CommandSource::WebServer, sink.last_request.source);
    TEST_ASSERT_EQUAL(DeviceId::Receiver, sink.last_request.device);
    TEST_ASSERT_EQUAL(DeviceCommand::VolumeUp, sink.last_request.command);
    TEST_ASSERT_EQUAL(CommandResultStatus::Transmitted, status);
}

TEST_CASE("command_manager_execute rejects unsupported command for device", "[command_manager]")
{
    command_sink_registry_clear();
    RecordingSink sink;
    TEST_ASSERT_EQUAL(ESP_OK, command_sink_register(DeviceId::Receiver, &sink));

    CommandRequest request = {
        .source = CommandSource::WebServer,
        .device = DeviceId::Receiver,
        .command = DeviceCommand::ChannelUp
    };
    CommandResultStatus status = CommandResultStatus::Dispatched;

    TEST_ASSERT_EQUAL(ESP_ERR_NOT_SUPPORTED, command_manager_execute(request, &status));
    TEST_ASSERT_EQUAL(0, sink.call_count);
}

TEST_CASE("command_manager_execute reports missing sink as invalid state", "[command_manager]")
{
    command_sink_registry_clear();

    CommandRequest request = {
        .source = CommandSource::WebServer,
        .device = DeviceId::Receiver,
        .command = DeviceCommand::VolumeUp
    };
    CommandResultStatus status = CommandResultStatus::Dispatched;

    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, command_manager_execute(request, &status));
}
