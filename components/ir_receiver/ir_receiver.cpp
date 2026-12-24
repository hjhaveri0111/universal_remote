
#include "ir_receiver.h"

#include "driver/rmt_rx.h"
#include "esp_log.h"
#include "esp_check.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace
{
    constexpr char TAG[] = "ir_receiver";

    // IR receiver OUT is connected to ESP32 D23 (GPIO23).
    constexpr gpio_num_t IR_RECEIVER_GPIO = GPIO_NUM_23;

    // RMT resolution: 1 MHz = 1 microsecond per tick.
    constexpr uint32_t RMT_RESOLUTION_HZ = 1'000'000;

    // Software receive buffer.
    constexpr size_t RMT_BUFFER_SIZE = 128;

    // RMT hardware memory allocation.
    constexpr size_t RMT_MEM_BLOCK_SYMBOLS = 64;

    struct ReceiverState
    {
        rmt_channel_handle_t channel = nullptr;
        TaskHandle_t task = nullptr;
        size_t received_count = 0;
    };

    ReceiverState receiver_state;

    rmt_symbol_word_t receive_buffer[RMT_BUFFER_SIZE];

    const rmt_receive_config_t receive_config = {
        .signal_range_min_ns = 1'000,
        .signal_range_max_ns = 12'000'000,
        .flags = {}
    };

    // Called by the RMT driver when reception completes.
    bool on_receive_done(
        rmt_channel_handle_t channel,
        const rmt_rx_done_event_data_t* event_data,
        void* user_data
    )
    {
        auto* state = static_cast<ReceiverState*>(user_data);

        state->received_count = event_data->num_symbols;

        BaseType_t higher_priority_task_woken = pdFALSE;

        vTaskNotifyGiveFromISR(
            state->task,
            &higher_priority_task_woken
        );

        return higher_priority_task_woken == pdTRUE;
    }

    // Processes captured IR symbols outside interrupt context.
    void receiver_task(void* arg)
    {
        auto* state = static_cast<ReceiverState*>(arg);

        while (true)
        {
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

            ESP_LOGI(
                TAG,
                "Received %u RMT symbols",
                static_cast<unsigned>(state->received_count)
            );

            for (size_t i = 0; i < state->received_count; ++i)
            {
                const auto& symbol = receive_buffer[i];

                ESP_LOGI(
                    TAG,
                    "[%03u] level=%u duration=%u us | "
                    "level=%u duration=%u us",
                    static_cast<unsigned>(i),
                    symbol.level0,
                    symbol.duration0,
                    symbol.level1,
                    symbol.duration1
                );
            }

            // Arm reception again for the next IR transmission.
            esp_err_t result = rmt_receive(
                state->channel,
                receive_buffer,
                sizeof(receive_buffer),
                &receive_config
            );

            if (result != ESP_OK)
            {
                ESP_LOGE(
                    TAG,
                    "Failed to restart reception: %s",
                    esp_err_to_name(result)
                );

                vTaskDelay(pdMS_TO_TICKS(100));
            }
        }
    }
}

esp_err_t ir_receiver_init()
{
    rmt_rx_channel_config_t channel_config = {};

    channel_config.gpio_num = IR_RECEIVER_GPIO;
    channel_config.clk_src = RMT_CLK_SRC_DEFAULT;
    channel_config.resolution_hz = RMT_RESOLUTION_HZ;
    channel_config.mem_block_symbols = RMT_MEM_BLOCK_SYMBOLS;
    channel_config.flags.invert_in = false;
    channel_config.flags.with_dma = false;

    ESP_LOGI(
        TAG,
        "Creating RMT receive channel on GPIO %d",
        IR_RECEIVER_GPIO
    );

    ESP_RETURN_ON_ERROR(
        rmt_new_rx_channel(
            &channel_config,
            &receiver_state.channel
        ),
        TAG,
        "Failed to create RMT channel"
    );

    // Register receive-completion callback.
    rmt_rx_event_callbacks_t callbacks = {};

    callbacks.on_recv_done = on_receive_done;

    ESP_RETURN_ON_ERROR(
        rmt_rx_register_event_callbacks(
            receiver_state.channel,
            &callbacks,
            &receiver_state
        ),
        TAG,
        "Failed to register receive callback"
    );

    // Create task responsible for processing received symbols.
    BaseType_t task_result = xTaskCreate(
        receiver_task,
        "ir_receiver",
        4096,
        &receiver_state,
        5,
        &receiver_state.task
    );

    if (task_result != pdPASS)
    {
        return ESP_ERR_NO_MEM;
    }

    // Enable the RMT channel.
    ESP_RETURN_ON_ERROR(
        rmt_enable(receiver_state.channel),
        TAG,
        "Failed to enable RMT channel"
    );

    // Start receiving.
    ESP_RETURN_ON_ERROR(
        rmt_receive(
            receiver_state.channel,
            receive_buffer,
            sizeof(receive_buffer),
            &receive_config
        ),
        TAG,
        "Failed to start reception"
    );

    ESP_LOGI(
        TAG,
        "IR receiver initialized on GPIO %d",
        IR_RECEIVER_GPIO
    );

    return ESP_OK;
}
