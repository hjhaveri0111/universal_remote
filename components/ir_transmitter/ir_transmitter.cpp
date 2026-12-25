#include "ir_transmitter.h"

#include "driver/rmt_encoder.h"

#include "esp_check.h"
#include "esp_log.h"

namespace
{
    constexpr char TAG[] = "ir_transmitter";

    constexpr gpio_num_t IR_TRANSMITTER_GPIO = GPIO_NUM_21;

    constexpr uint32_t RMT_RESOLUTION_HZ = 1'000'000;
    constexpr uint32_t IR_CARRIER_HZ = 38'000;

    // Yamaha Volume Up, captured from the original remote.
    constexpr uint32_t VOLUME_UP_CODE = 0xE51A857A;

    // NEC timing, in microseconds.
    constexpr uint16_t LEADER_MARK_US = 9000;
    constexpr uint16_t LEADER_SPACE_US = 4500;
    constexpr uint16_t BIT_MARK_US = 560;
    constexpr uint16_t ZERO_SPACE_US = 560;
    constexpr uint16_t ONE_SPACE_US = 1690;

    constexpr size_t NEC_SYMBOL_COUNT = 34;

    rmt_channel_handle_t tx_channel = nullptr;
    rmt_encoder_handle_t copy_encoder = nullptr;
}

// Build one complete NEC frame.
void ir_transmitter_build_nec_frame(
    uint32_t code,
    rmt_symbol_word_t* symbols
)
{
    // Leader pulse.
    symbols[0].level0 = 1;
    symbols[0].duration0 = LEADER_MARK_US;
    symbols[0].level1 = 0;
    symbols[0].duration1 = LEADER_SPACE_US;

    // 32 data bits, transmitted least-significant bit first.
    for (size_t bit = 0; bit < 32; ++bit)
    {
        const bool is_one = (code & (1UL << bit)) != 0;

        symbols[bit + 1].level0 = 1;
        symbols[bit + 1].duration0 = BIT_MARK_US;

        symbols[bit + 1].level1 = 0;
        symbols[bit + 1].duration1 =
            is_one ? ONE_SPACE_US : ZERO_SPACE_US;
    }

    // Final mark.
    symbols[33].level0 = 1;
    symbols[33].duration0 = BIT_MARK_US;
    symbols[33].level1 = 0;
    symbols[33].duration1 = 0;
}

esp_err_t ir_transmitter_init()
{
    ESP_LOGI(
        TAG,
        "Initializing IR transmitter on GPIO %d",
        IR_TRANSMITTER_GPIO
    );

    // Configure the RMT TX channel.
    rmt_tx_channel_config_t channel_config = {};

    channel_config.gpio_num = IR_TRANSMITTER_GPIO;
    channel_config.clk_src = RMT_CLK_SRC_DEFAULT;
    channel_config.resolution_hz = RMT_RESOLUTION_HZ;
    channel_config.mem_block_symbols = 64;
    channel_config.trans_queue_depth = 4;
    channel_config.flags.invert_out = false;
    channel_config.flags.with_dma = false;

    ESP_RETURN_ON_ERROR(
        rmt_new_tx_channel(
            &channel_config,
            &tx_channel
        ),
        TAG,
        "Failed to create RMT TX channel"
    );

    // Configure the 38 kHz IR carrier.
    rmt_carrier_config_t carrier_config = {};

    carrier_config.frequency_hz = IR_CARRIER_HZ;
    carrier_config.duty_cycle = 0.33;
    carrier_config.flags.polarity_active_low = false;

    ESP_RETURN_ON_ERROR(
        rmt_apply_carrier(
            tx_channel,
            &carrier_config
        ),
        TAG,
        "Failed to configure IR carrier"
    );

    // We already build raw RMT symbols, so use the copy encoder.
    rmt_copy_encoder_config_t encoder_config = {};

    ESP_RETURN_ON_ERROR(
        rmt_new_copy_encoder(
            &encoder_config,
            &copy_encoder
        ),
        TAG,
        "Failed to create RMT copy encoder"
    );

    ESP_RETURN_ON_ERROR(
        rmt_enable(tx_channel),
        TAG,
        "Failed to enable RMT TX channel"
    );

    ESP_LOGI(TAG, "IR transmitter initialized");

    return ESP_OK;
}

esp_err_t ir_transmitter_send_nec(uint32_t code)
{
    if (tx_channel == nullptr || copy_encoder == nullptr)
    {
        return ESP_ERR_INVALID_STATE;
    }

    rmt_symbol_word_t symbols[NEC_SYMBOL_COUNT] = {};

    ir_transmitter_build_nec_frame(
        code,
        symbols
    );

    rmt_transmit_config_t transmit_config = {};

    transmit_config.loop_count = 0;

    ESP_LOGI(
        TAG,
        "Sending NEC code: 0x%08lX",
        static_cast<unsigned long>(code)
    );

    ESP_RETURN_ON_ERROR(
        rmt_transmit(
            tx_channel,
            copy_encoder,
            symbols,
            sizeof(symbols),
            &transmit_config
        ),
        TAG,
        "Failed to start IR transmission"
    );

    // Keep the stack-allocated symbols alive until transmission completes.
    ESP_RETURN_ON_ERROR(
        rmt_tx_wait_all_done(
            tx_channel,
            1000
        ),
        TAG,
        "IR transmission timed out"
    );

    ESP_LOGI(TAG, "IR transmission completed");

    return ESP_OK;
}

esp_err_t ir_transmitter_send_volume_up()
{
    // Preserve the verified Yamaha RX-V867 Volume Up path.
    return ir_transmitter_send_nec(VOLUME_UP_CODE);
}
