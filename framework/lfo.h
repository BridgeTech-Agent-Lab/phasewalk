/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_LFO_H
#define FM1_FRAMEWORK_LFO_H

#include <stdint.h>

enum {
    FM_LFO_MAX = 16u,
    FM_LFO_SAMPLE_RATE_MAX_HZ = 65535u,
    FM_LFO_RATE_MIN_Q16 = 655u,       /* approximately 0.01 Hz */
    FM_LFO_RATE_MAX_Q16 = 1310720u,  /* 20 Hz */
    FM_LFO_DELAY_MAX_MS = 2000u,
    FM_LFO_Q15_MAX = 32767
};

typedef enum {
    FM_LFO_SINE = 0,
    FM_LFO_TRIANGLE = 1,
    FM_LFO_SAW_RISING = 2,
    FM_LFO_SAW_FALLING = 3,
    FM_LFO_SQUARE = 4
} FmLfoWaveform;

typedef struct {
    uint32_t phase_q32;
    uint32_t phase_offset_q32;
    uint32_t phase_increment_q32;
    uint32_t sample_rate_hz;
    uint32_t rate_q16;
    uint32_t delay_samples;
    uint32_t delay_remaining;
    int16_t offset_q15;
    uint16_t depth_q15;
    uint8_t waveform;
    uint8_t unipolar;
    uint8_t inverted;
    uint8_t sync_to_master;
    uint8_t enabled;
    uint8_t retrigger_on_note;
} FmLfo;

typedef struct {
    FmLfo slots[FM_LFO_MAX];
    uint32_t sample_rate_hz;
    uint32_t sync_phase_q32;
    uint8_t sync_phase_valid;
    uint8_t count;
} FmLfoBank;

/* A compact quarter-wave table keeps sine evaluation deterministic and avoids
 * target floating-point or wide-division helpers in the audio callback. */
static const int16_t fm_lfo_sine_quarter[65] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602,
    6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767
};

static inline int32_t fm_lfo_clamp_q15(int32_t value, int unipolar)
{
    int32_t minimum = unipolar ? 0 : -32768;

    if (value < minimum)
        return minimum;
    if (value > FM_LFO_Q15_MAX)
        return FM_LFO_Q15_MAX;
    return value;
}

static inline uint32_t fm_lfo_clamp_rate_q16(uint32_t rate_q16)
{
    if (rate_q16 < FM_LFO_RATE_MIN_Q16)
        return FM_LFO_RATE_MIN_Q16;
    if (rate_q16 > FM_LFO_RATE_MAX_Q16)
        return FM_LFO_RATE_MAX_Q16;
    return rate_q16;
}

/* Convert Hz in Q16.16 to a Q0.32 phase increment without 64-bit division.
 * FM-1 sample rates fit the documented 16-bit limit, so the remainder shift
 * remains inside uint32_t. This helper is called during configuration, never
 * from the per-sample path. */
static inline uint32_t fm_lfo_phase_increment(uint32_t sample_rate_hz,
                                              uint32_t rate_q16)
{
    uint32_t whole;
    uint32_t remainder;
    uint32_t fractional;

    if (!sample_rate_hz || sample_rate_hz > FM_LFO_SAMPLE_RATE_MAX_HZ)
        return 0u;
    rate_q16 = fm_lfo_clamp_rate_q16(rate_q16);
    whole = rate_q16 / sample_rate_hz;
    remainder = rate_q16 % sample_rate_hz;
    if (whole > 0xFFFFu)
        return UINT32_MAX;
    fractional = (remainder << 16) / sample_rate_hz;
    return (whole << 16) + fractional;
}

static inline int32_t fm_lfo_sine_q15(uint32_t phase_q32)
{
    uint32_t quadrant = phase_q32 >> 30;
    uint32_t index = (phase_q32 >> 24) & 0x3Fu;
    uint32_t fraction = (phase_q32 >> 8) & 0xFFFFu;
    int32_t a;
    int32_t b;

    switch (quadrant) {
    case 0u:
        a = fm_lfo_sine_quarter[index];
        b = fm_lfo_sine_quarter[index + 1u];
        break;
    case 1u:
        a = fm_lfo_sine_quarter[64u - index];
        b = fm_lfo_sine_quarter[63u - index];
        break;
    case 2u:
        a = -fm_lfo_sine_quarter[index];
        b = -fm_lfo_sine_quarter[index + 1u];
        break;
    default:
        a = -fm_lfo_sine_quarter[64u - index];
        b = -fm_lfo_sine_quarter[63u - index];
        break;
    }
    return a + ((b - a) * (int32_t)fraction) / 65536;
}

static inline int32_t fm_lfo_raw_q15(const FmLfo *lfo)
{
    uint32_t phase;

    if (!lfo)
        return 0;
    phase = lfo->phase_q32 + lfo->phase_offset_q32;
    switch (lfo->waveform) {
    case FM_LFO_SINE:
        return fm_lfo_sine_q15(phase);
    case FM_LFO_TRIANGLE:
        if (phase < 0x80000000u)
            return (int32_t)(phase >> 15) - 32768;
        return 98303 - (int32_t)(phase >> 15);
    case FM_LFO_SAW_RISING:
        return (int32_t)(phase >> 16) - 32768;
    case FM_LFO_SAW_FALLING:
        return 32767 - (int32_t)(phase >> 16);
    case FM_LFO_SQUARE:
        return phase < 0x80000000u ? 32767 : -32768;
    default:
        return 0;
    }
}

static inline void fm_lfo_init(FmLfo *lfo, uint32_t sample_rate_hz)
{
    if (!lfo)
        return;
    *lfo = (FmLfo){0};
    lfo->sample_rate_hz = sample_rate_hz;
    lfo->rate_q16 = FM_LFO_RATE_MIN_Q16;
    lfo->depth_q15 = FM_LFO_Q15_MAX;
    lfo->waveform = FM_LFO_SINE;
    lfo->phase_increment_q32 =
        fm_lfo_phase_increment(sample_rate_hz, lfo->rate_q16);
}

static inline void fm_lfo_reset(FmLfo *lfo)
{
    if (lfo) {
        lfo->phase_q32 = 0u;
        lfo->delay_remaining = lfo->delay_samples;
    }
}

static inline void fm_lfo_set_phase_offset_q32(FmLfo *lfo,
                                                uint32_t phase_q32)
{
    if (lfo)
        lfo->phase_offset_q32 = phase_q32;
}

static inline void fm_lfo_set_delay_ms(FmLfo *lfo, uint32_t delay_ms)
{
    if (!lfo || !lfo->sample_rate_hz)
        return;
    if (delay_ms > FM_LFO_DELAY_MAX_MS)
        delay_ms = FM_LFO_DELAY_MAX_MS;
    lfo->delay_samples = (delay_ms * lfo->sample_rate_hz) / 1000u;
}

static inline int fm_lfo_set_rate_q16(FmLfo *lfo, uint32_t rate_q16)
{
    if (!lfo || !lfo->sample_rate_hz ||
        lfo->sample_rate_hz > FM_LFO_SAMPLE_RATE_MAX_HZ)
        return 0;
    lfo->rate_q16 = fm_lfo_clamp_rate_q16(rate_q16);
    lfo->phase_increment_q32 =
        fm_lfo_phase_increment(lfo->sample_rate_hz, lfo->rate_q16);
    return 1;
}

static inline void fm_lfo_set_waveform(FmLfo *lfo, FmLfoWaveform waveform)
{
    if (lfo && waveform <= FM_LFO_SQUARE)
        lfo->waveform = (uint8_t)waveform;
}

static inline void fm_lfo_set_depth_q15(FmLfo *lfo, uint32_t depth_q15)
{
    if (lfo)
        lfo->depth_q15 = depth_q15 > FM_LFO_Q15_MAX
            ? FM_LFO_Q15_MAX : (uint16_t)depth_q15;
}

static inline void fm_lfo_set_offset_q15(FmLfo *lfo, int32_t offset_q15)
{
    if (lfo)
        lfo->offset_q15 = (int16_t)fm_lfo_clamp_q15(offset_q15, 0);
}

static inline void fm_lfo_set_unipolar(FmLfo *lfo, int unipolar)
{
    if (lfo)
        lfo->unipolar = unipolar ? 1u : 0u;
}

static inline void fm_lfo_set_inverted(FmLfo *lfo, int inverted)
{
    if (lfo)
        lfo->inverted = inverted ? 1u : 0u;
}

static inline void fm_lfo_set_sync_to_master(FmLfo *lfo, int sync)
{
    if (lfo)
        lfo->sync_to_master = sync ? 1u : 0u;
}

static inline void fm_lfo_set_enabled(FmLfo *lfo, int enabled)
{
    if (lfo)
        lfo->enabled = enabled ? 1u : 0u;
}

static inline void fm_lfo_set_retrigger(FmLfo *lfo, int retrigger)
{
    if (lfo)
        lfo->retrigger_on_note = retrigger ? 1u : 0u;
}

/* Return the current normalized value, then advance one audio sample. */
static inline int32_t fm_lfo_sample(FmLfo *lfo)
{
    int32_t raw;
    int32_t value;

    if (!lfo || !lfo->enabled)
        return 0;
    if (lfo->delay_remaining) {
        --lfo->delay_remaining;
        return 0;
    }
    raw = fm_lfo_raw_q15(lfo);
    lfo->phase_q32 += lfo->phase_increment_q32;
    if (lfo->inverted)
        raw = -raw;
    if (lfo->unipolar)
        raw = (raw + 32768) / 2;
    value = (raw * (int32_t)lfo->depth_q15) / FM_LFO_Q15_MAX;
    return fm_lfo_clamp_q15(value + lfo->offset_q15, lfo->unipolar);
}

static inline int fm_lfo_bank_init(FmLfoBank *bank, uint32_t sample_rate_hz,
                                   uint32_t count)
{
    if (!bank || !sample_rate_hz ||
        sample_rate_hz > FM_LFO_SAMPLE_RATE_MAX_HZ || count > FM_LFO_MAX)
        return 0;
    *bank = (FmLfoBank){0};
    bank->sample_rate_hz = sample_rate_hz;
    bank->count = (uint8_t)count;
    for (uint32_t index = 0u; index < count; ++index)
        fm_lfo_init(&bank->slots[index], sample_rate_hz);
    return 1;
}

static inline FmLfo *fm_lfo_bank_slot(FmLfoBank *bank, uint32_t index)
{
    if (!bank || index >= bank->count)
        return 0;
    return &bank->slots[index];
}

static inline int32_t fm_lfo_bank_sample(FmLfoBank *bank, uint32_t index)
{
    FmLfo *lfo = fm_lfo_bank_slot(bank, index);

    if (!lfo)
        return 0;
    if (index == 0u) {
        int32_t value = fm_lfo_sample(lfo);
        bank->sync_phase_q32 = lfo->phase_q32 - lfo->phase_increment_q32;
        bank->sync_phase_valid = 1u;
        return value;
    }
    if (lfo->sync_to_master && bank->sync_phase_valid)
        lfo->phase_q32 = bank->sync_phase_q32;
    return fm_lfo_sample(lfo);
}

static inline void fm_lfo_bank_reset(FmLfoBank *bank)
{
    if (!bank)
        return;
    for (uint32_t index = 0u; index < bank->count; ++index)
        fm_lfo_reset(&bank->slots[index]);
    bank->sync_phase_valid = 0u;
}

static inline void fm_lfo_bank_retrigger(FmLfoBank *bank)
{
    if (!bank)
        return;
    bank->sync_phase_valid = 0u;
    for (uint32_t index = 0u; index < bank->count; ++index) {
        if (bank->slots[index].retrigger_on_note)
            fm_lfo_reset(&bank->slots[index]);
    }
}

#endif
