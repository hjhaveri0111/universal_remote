#pragma once

#include <stdint.h>

#include "driver/rmt_tx.h"
#include "esp_err.h"

/**
 * Builds a standard NEC frame (leader + 32 data bits LSB-first + trailing mark).
 * Exposed as a pure helper so frame encoding can be unit-tested without RMT hardware.
 * `symbols` must have room for 34 RMT symbols.
 */
void ir_transmitter_build_nec_frame(uint32_t code, rmt_symbol_word_t* symbols);

esp_err_t ir_transmitter_init();

/** Sends a 32-bit NEC code using the configured RMT TX channel. */
esp_err_t ir_transmitter_send_nec(uint32_t code);

/** Preserves the verified Yamaha RX-V867 Volume Up path. */
esp_err_t ir_transmitter_send_volume_up();
