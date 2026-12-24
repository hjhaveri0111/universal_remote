#include "wifi_manager.h"
#include "web_server.h"
#include "ir_transmitter.h"
#include "ir_command_sink.h"
#include "command_manager.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"

namespace
{
    constexpr char TAG[] = "main";

    void remote_event_handler(
        void* arg,
        esp_event_base_t event_base,
        int32_t event_id,
        void* event_data
    )
    {
        if (event_base == REMOTE_WIFI_EVENTS &&
            event_id == REMOTE_WIFI_READY)
        {
            ESP_LOGI(TAG, "Wi-Fi ready. Starting web server.");
            ESP_ERROR_CHECK(web_server_start());
        }
    }
}

extern "C" void app_main(void)
{
    // ESP_ERROR_CHECK(ir_receiver_init());
    ESP_ERROR_CHECK(ir_transmitter_init());
    ESP_ERROR_CHECK(ir_command_sink_init());
    ESP_ERROR_CHECK(wifi_manager_init());
    ESP_ERROR_CHECK(
        esp_event_handler_register(
            REMOTE_WIFI_EVENTS,
            REMOTE_WIFI_READY,
            remote_event_handler,
            nullptr
        )
    );

    ESP_ERROR_CHECK(wifi_manager_connect());

    // Temporary hardware test.
    vTaskDelay(pdMS_TO_TICKS(2000));

    CommandRequest request = {
        .source = CommandSource::Activity,
        .device = DeviceId::Receiver,
        .command = DeviceCommand::VolumeUp
    };
    CommandResultStatus status = CommandResultStatus::Dispatched;
    ESP_ERROR_CHECK(command_manager_execute(request, &status));
}
