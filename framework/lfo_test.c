/* SPDX-License-Identifier: MPL-2.0 */
#include "lfo.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

static int32_t absolute_value(int32_t value)
{
    return value < 0 ? -value : value;
}

int main(void)
{
    FmLfo lfo;
    FmLfoBank bank;
    int32_t value;
    int32_t master_value;

    CHECK(!fm_lfo_bank_init(&bank, 0u, 1u));
    CHECK(!fm_lfo_bank_init(&bank, 48000u, FM_LFO_MAX + 1u));
    CHECK(fm_lfo_bank_init(&bank, 48000u, FM_LFO_MAX));
    CHECK(bank.count == FM_LFO_MAX);
    CHECK(fm_lfo_bank_slot(&bank, FM_LFO_MAX - 1u) != 0);
    CHECK(fm_lfo_bank_slot(&bank, FM_LFO_MAX) == 0);

    fm_lfo_init(&lfo, 48000u);
    CHECK(lfo.rate_q16 == FM_LFO_RATE_MIN_Q16);
    CHECK(fm_lfo_set_rate_q16(&lfo, 0u));
    CHECK(lfo.rate_q16 == FM_LFO_RATE_MIN_Q16);
    CHECK(fm_lfo_set_rate_q16(&lfo, UINT32_MAX));
    CHECK(lfo.rate_q16 == FM_LFO_RATE_MAX_Q16);

    fm_lfo_set_enabled(&lfo, 1);
    fm_lfo_set_depth_q15(&lfo, FM_LFO_Q15_MAX);
    lfo.phase_increment_q32 = 0u;

    fm_lfo_set_waveform(&lfo, FM_LFO_SINE);
    lfo.phase_q32 = 0u;
    CHECK(absolute_value(fm_lfo_sample(&lfo)) < 2);
    lfo.phase_q32 = 0x40000000u;
    CHECK(fm_lfo_sample(&lfo) > 32000);
    lfo.phase_q32 = 0x80000000u;
    CHECK(absolute_value(fm_lfo_sample(&lfo)) < 2);
    lfo.phase_q32 = 0xC0000000u;
    CHECK(fm_lfo_sample(&lfo) < -32000);

    fm_lfo_set_waveform(&lfo, FM_LFO_TRIANGLE);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == -32768);
    lfo.phase_q32 = 0x40000000u;
    CHECK(absolute_value(fm_lfo_sample(&lfo)) < 2);
    lfo.phase_q32 = 0x80000000u;
    CHECK(fm_lfo_sample(&lfo) > 32000);

    fm_lfo_set_waveform(&lfo, FM_LFO_SAW_RISING);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == -32768);
    lfo.phase_q32 = 0x80000000u;
    CHECK(absolute_value(fm_lfo_sample(&lfo)) < 2);

    fm_lfo_set_waveform(&lfo, FM_LFO_SAW_FALLING);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == 32767);
    lfo.phase_q32 = 0x80000000u;
    CHECK(absolute_value(fm_lfo_sample(&lfo)) < 2);

    fm_lfo_set_waveform(&lfo, FM_LFO_SQUARE);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == 32767);
    lfo.phase_q32 = 0x80000000u;
    CHECK(fm_lfo_sample(&lfo) == -32768);

    fm_lfo_set_inverted(&lfo, 1);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == -32767);
    fm_lfo_set_inverted(&lfo, 0);
    fm_lfo_set_phase_offset_q32(&lfo, 0x80000000u);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == -32768);
    fm_lfo_set_phase_offset_q32(&lfo, 0u);

    fm_lfo_set_depth_q15(&lfo, 0u);
    fm_lfo_set_offset_q15(&lfo, 1234);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == 1234);
    fm_lfo_set_unipolar(&lfo, 1);
    fm_lfo_set_offset_q15(&lfo, 0);
    fm_lfo_set_depth_q15(&lfo, FM_LFO_Q15_MAX);
    lfo.phase_q32 = 0u;
    CHECK(fm_lfo_sample(&lfo) == 32767);
    lfo.phase_q32 = 0x80000000u;
    CHECK(fm_lfo_sample(&lfo) == 0);

    fm_lfo_set_unipolar(&lfo, 0);
    fm_lfo_set_retrigger(&lfo, 1);
    lfo.phase_q32 = 123u;
    fm_lfo_reset(&lfo);
    CHECK(lfo.phase_q32 == 0u);
    lfo.phase_q32 = 123u;
    fm_lfo_set_enabled(&lfo, 0);
    CHECK(fm_lfo_sample(&lfo) == 0 && lfo.phase_q32 == 123u);

    CHECK(fm_lfo_set_rate_q16(&lfo, 65536u));
    CHECK(fm_lfo_phase_increment(1000u, 65536u) > 4000000u);
    CHECK(fm_lfo_phase_increment(1000u, 65536u) < 5000000u);
    CHECK(fm_lfo_phase_increment(1000u, 65536u) < UINT32_MAX);

    fm_lfo_init(&lfo, 1000u);
    fm_lfo_set_waveform(&lfo, FM_LFO_SQUARE);
    fm_lfo_set_delay_ms(&lfo, 2u);
    fm_lfo_set_enabled(&lfo, 1);
    fm_lfo_reset(&lfo);
    CHECK(lfo.delay_samples == 2u);
    CHECK(fm_lfo_sample(&lfo) == 0);
    CHECK(fm_lfo_sample(&lfo) == 0);
    CHECK(fm_lfo_sample(&lfo) == 32767);

    fm_lfo_set_enabled(&bank.slots[0], 1);
    fm_lfo_set_retrigger(&bank.slots[0], 1);
    bank.slots[0].phase_q32 = 123u;
    bank.slots[1].phase_q32 = 456u;
    fm_lfo_bank_retrigger(&bank);
    CHECK(bank.slots[0].phase_q32 == 0u);
    CHECK(bank.slots[1].phase_q32 == 456u);
    fm_lfo_bank_reset(&bank);
    for (uint32_t index = 0u; index < FM_LFO_MAX; ++index) {
        fm_lfo_set_enabled(&bank.slots[index], 1);
        value = fm_lfo_bank_sample(&bank, index);
        CHECK(value >= -32768 && value <= 32767);
    }
    CHECK(fm_lfo_bank_sample(&bank, FM_LFO_MAX) == 0);

    CHECK(fm_lfo_bank_init(&bank, 48000u, 2u));
    fm_lfo_set_enabled(&bank.slots[0], 1);
    fm_lfo_set_enabled(&bank.slots[1], 1);
    fm_lfo_set_waveform(&bank.slots[0], FM_LFO_SQUARE);
    fm_lfo_set_waveform(&bank.slots[1], FM_LFO_SQUARE);
    fm_lfo_set_sync_to_master(&bank.slots[1], 1);
    bank.slots[0].phase_q32 = 0u;
    bank.slots[1].phase_q32 = 0x80000000u;
    master_value = fm_lfo_bank_sample(&bank, 0u);
    value = fm_lfo_bank_sample(&bank, 1u);
    CHECK(master_value == value);
    return 0;
}
