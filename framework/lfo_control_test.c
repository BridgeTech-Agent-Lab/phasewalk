/* SPDX-License-Identifier: MPL-2.0 */
#include "lfo_control.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmLfoControl control;
    FmLfo lfo;

    fm_lfo_init(&lfo, 44100u);
    fm_lfo_control_init(&control, 655u, 1310720u);
    CHECK(control.rate == 0u);
    CHECK(control.depth == 0u);
    CHECK(control.offset == FM_LFO_CONTROL_DEFAULT_OFFSET);
    CHECK(control.phase == 0u);
    CHECK(control.mode == 0u);
    CHECK(control.delay == 0u);
    CHECK(fm_lfo_control_rate_q16(&control, 0u) == 655u);
    CHECK(fm_lfo_control_rate_q16(&control, 127u) == 1310720u);
    CHECK(fm_lfo_control_offset_q15(0u) == -32768);
    CHECK(fm_lfo_control_offset_q15(64u) == 0);
    CHECK(fm_lfo_control_offset_q15(127u) == FM_LFO_Q15_MAX);

    control.rate = 64u;
    control.depth = 127u;
    control.offset = 64u;
    control.phase = 32u;
    control.mode = FM_LFO_MODE_INVERT | FM_LFO_MODE_RESET |
                   FM_LFO_MODE_SYNC;
    control.waveform = FM_LFO_TRIANGLE;
    control.enabled = 1u;
    control.retrigger_on_note = 1u;
    fm_lfo_control_apply(&control, &lfo);
    CHECK(lfo.rate_q16 > 655u && lfo.rate_q16 < 1310720u);
    CHECK(lfo.depth_q15 == FM_LFO_Q15_MAX);
    CHECK(lfo.offset_q15 == 0);
    CHECK(lfo.phase_offset_q32 == (32u << 25));
    CHECK(lfo.inverted == 1u);
    CHECK(lfo.sync_to_master == 1u);
    CHECK(lfo.delay_samples == 0u);
    fm_lfo_control_set_delay(&control, &lfo, 127u);
    CHECK(control.delay == 127u);
    CHECK(fm_lfo_control_delay_ms(&control) == FM_LFO_DELAY_MAX_MS);
    CHECK(lfo.delay_samples == 88200u);
    CHECK(lfo.waveform == FM_LFO_TRIANGLE);
    CHECK(lfo.enabled == 1u);
    CHECK(lfo.retrigger_on_note == 1u);
    fm_lfo_control_set_mode(&control, &lfo, 255u);
    CHECK(control.mode == 7u);
    fm_lfo_control_set_phase(&control, &lfo, 255u);
    CHECK(control.phase == 127u);

    fm_lfo_control_set_rate(&control, &lfo, 255u);
    CHECK(control.rate == 127u);
    fm_lfo_control_set_depth(&control, &lfo, 32u);
    CHECK(control.depth == 32u && lfo.depth_q15 < FM_LFO_Q15_MAX);
    fm_lfo_control_set_offset(&control, &lfo, 0u);
    CHECK(control.offset == 0u && lfo.offset_q15 == -32768);
    fm_lfo_control_set_waveform(&control, &lfo, (FmLfoWaveform)99u);
    CHECK(control.waveform == FM_LFO_SINE);
    fm_lfo_control_set_enabled(&control, &lfo, 0);
    CHECK(lfo.enabled == 0u);
    return 0;
}
