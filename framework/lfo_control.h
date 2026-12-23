/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_LFO_CONTROL_H
#define FM1_FRAMEWORK_LFO_CONTROL_H

#include "lfo.h"

enum {
    FM_LFO_CONTROL_MAX = 127u,
    FM_LFO_CONTROL_DEFAULT_OFFSET = 64u,
    FM_LFO_MODE_INVERT = 1u << 0,
    FM_LFO_MODE_RESET = 1u << 1,
    FM_LFO_MODE_SYNC = 1u << 2,
};

/* Product-owned normalized controls for one LFO slot. This is deliberately
 * separate from the UI and MIDI layers: a product may expose these values on
 * encoders, CCs, presets, or not expose them at all. */
typedef struct {
    uint8_t rate;
    uint8_t depth;
    uint8_t offset;
    uint8_t phase;
    uint8_t mode;
    uint8_t delay;
    uint8_t waveform;
    uint8_t unipolar;
    uint8_t enabled;
    uint8_t retrigger_on_note;
    uint32_t rate_min_q16;
    uint32_t rate_max_q16;
    uint32_t delay_max_ms;
} FmLfoControl;

static inline uint8_t fm_lfo_control_clamp(uint32_t value)
{
    return (uint8_t)(value > FM_LFO_CONTROL_MAX
        ? FM_LFO_CONTROL_MAX : value);
}

static inline uint32_t fm_lfo_control_rate_q16(
    const FmLfoControl *control, uint8_t value)
{
    uint32_t minimum;
    uint32_t maximum;
    uint32_t range;

    if (!control)
        return FM_LFO_RATE_MIN_Q16;
    minimum = control->rate_min_q16;
    maximum = control->rate_max_q16;
    if (minimum < FM_LFO_RATE_MIN_Q16)
        minimum = FM_LFO_RATE_MIN_Q16;
    if (maximum > FM_LFO_RATE_MAX_Q16)
        maximum = FM_LFO_RATE_MAX_Q16;
    if (maximum < minimum)
        maximum = minimum;
    range = maximum - minimum;
    return minimum + (range * value) / FM_LFO_CONTROL_MAX;
}

static inline int32_t fm_lfo_control_offset_q15(uint8_t value)
{
    if (value <= FM_LFO_CONTROL_DEFAULT_OFFSET)
        return -((int32_t)(FM_LFO_CONTROL_DEFAULT_OFFSET - value) * 32768) /
               FM_LFO_CONTROL_DEFAULT_OFFSET;
    return ((int32_t)(value - FM_LFO_CONTROL_DEFAULT_OFFSET) * FM_LFO_Q15_MAX) /
           (FM_LFO_CONTROL_MAX - FM_LFO_CONTROL_DEFAULT_OFFSET);
}

static inline uint32_t fm_lfo_control_phase_q32(uint8_t value)
{
    return (uint32_t)value << 25;
}

static inline void fm_lfo_control_init(FmLfoControl *control,
                                       uint32_t rate_min_q16,
                                       uint32_t rate_max_q16)
{
    if (!control)
        return;
    *control = (FmLfoControl){0};
    control->rate_min_q16 = rate_min_q16;
    control->rate_max_q16 = rate_max_q16;
    control->delay_max_ms = FM_LFO_DELAY_MAX_MS;
    control->offset = FM_LFO_CONTROL_DEFAULT_OFFSET;
    control->waveform = FM_LFO_SINE;
}

static inline void fm_lfo_control_apply(const FmLfoControl *control,
                                        FmLfo *lfo)
{
    if (!control || !lfo)
        return;
    fm_lfo_set_rate_q16(lfo, fm_lfo_control_rate_q16(control,
                                                      control->rate));
    fm_lfo_set_depth_q15(lfo,
                         ((uint32_t)control->depth * FM_LFO_Q15_MAX) /
                         FM_LFO_CONTROL_MAX);
    fm_lfo_set_offset_q15(lfo,
                          fm_lfo_control_offset_q15(control->offset));
    fm_lfo_set_phase_offset_q32(lfo,
                                fm_lfo_control_phase_q32(control->phase));
    fm_lfo_set_delay_ms(lfo,
                        ((uint32_t)control->delay * control->delay_max_ms) /
                        FM_LFO_CONTROL_MAX);
    fm_lfo_set_waveform(lfo, (FmLfoWaveform)control->waveform);
    fm_lfo_set_unipolar(lfo, control->unipolar);
    fm_lfo_set_inverted(lfo, control->mode & FM_LFO_MODE_INVERT);
    fm_lfo_set_sync_to_master(lfo, control->mode & FM_LFO_MODE_SYNC);
    fm_lfo_set_enabled(lfo, control->enabled);
    fm_lfo_set_retrigger(lfo, control->retrigger_on_note ||
                         (control->mode & FM_LFO_MODE_RESET));
}

static inline void fm_lfo_control_set_rate(FmLfoControl *control,
                                           FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->rate = fm_lfo_control_clamp(value);
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_depth(FmLfoControl *control,
                                            FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->depth = fm_lfo_control_clamp(value);
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_offset(FmLfoControl *control,
                                             FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->offset = fm_lfo_control_clamp(value);
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_phase(FmLfoControl *control,
                                            FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->phase = fm_lfo_control_clamp(value);
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_mode(FmLfoControl *control,
                                           FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->mode = (uint8_t)(value & 7u);
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_delay(FmLfoControl *control,
                                            FmLfo *lfo, uint32_t value)
{
    if (!control)
        return;
    control->delay = fm_lfo_control_clamp(value);
    fm_lfo_control_apply(control, lfo);
}

static inline uint32_t fm_lfo_control_delay_ms(
    const FmLfoControl *control)
{
    if (!control)
        return 0u;
    return ((uint32_t)control->delay * control->delay_max_ms) /
           FM_LFO_CONTROL_MAX;
}

static inline void fm_lfo_control_set_waveform(FmLfoControl *control,
                                               FmLfo *lfo,
                                               FmLfoWaveform waveform)
{
    if (!control)
        return;
    if (waveform > FM_LFO_SQUARE)
        waveform = FM_LFO_SINE;
    control->waveform = (uint8_t)waveform;
    fm_lfo_control_apply(control, lfo);
}

static inline void fm_lfo_control_set_enabled(FmLfoControl *control,
                                              FmLfo *lfo, int enabled)
{
    if (!control)
        return;
    control->enabled = enabled ? 1u : 0u;
    fm_lfo_control_apply(control, lfo);
}

#endif
