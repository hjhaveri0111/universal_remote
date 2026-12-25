#include "unity.h"

#include "ir_transmitter.h"

namespace
{
    // NEC timings in microseconds (match ir_transmitter.cpp).
    constexpr uint16_t LEADER_MARK_US = 9000;
    constexpr uint16_t LEADER_SPACE_US = 4500;
    constexpr uint16_t BIT_MARK_US = 560;
    constexpr uint16_t ZERO_SPACE_US = 560;
    constexpr uint16_t ONE_SPACE_US = 1690;
}

TEST_CASE("ir_transmitter_build_nec_frame encodes leader data and trailing mark", "[ir_transmitter]")
{
    // Yamaha Volume Up code used by the verified path.
    const uint32_t code = 0xE51A857A;
    rmt_symbol_word_t symbols[34] = {};

    ir_transmitter_build_nec_frame(code, symbols);

    // Leader pulse.
    TEST_ASSERT_EQUAL_UINT16(1, symbols[0].level0);
    TEST_ASSERT_EQUAL_UINT16(LEADER_MARK_US, symbols[0].duration0);
    TEST_ASSERT_EQUAL_UINT16(0, symbols[0].level1);
    TEST_ASSERT_EQUAL_UINT16(LEADER_SPACE_US, symbols[0].duration1);

    // 32 data bits, least-significant bit first.
    for (size_t bit = 0; bit < 32; ++bit)
    {
        const bool is_one = (code & (1UL << bit)) != 0;

        TEST_ASSERT_EQUAL_UINT16(1, symbols[bit + 1].level0);
        TEST_ASSERT_EQUAL_UINT16(BIT_MARK_US, symbols[bit + 1].duration0);
        TEST_ASSERT_EQUAL_UINT16(0, symbols[bit + 1].level1);
        TEST_ASSERT_EQUAL_UINT16(
            is_one ? ONE_SPACE_US : ZERO_SPACE_US,
            symbols[bit + 1].duration1
        );
    }

    // Final mark (end-of-frame).
    TEST_ASSERT_EQUAL_UINT16(1, symbols[33].level0);
    TEST_ASSERT_EQUAL_UINT16(BIT_MARK_US, symbols[33].duration0);
    TEST_ASSERT_EQUAL_UINT16(0, symbols[33].level1);
    TEST_ASSERT_EQUAL_UINT16(0, symbols[33].duration1);
}
