/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_ARP_H
#define FM1_FRAMEWORK_ARP_H

#include <stdint.h>

#include "midi.h"

enum {
    FM_ARP_NOTE_COUNT = 128,
    FM_ARP_TEMPO_MIN = 40,
    FM_ARP_TEMPO_MAX = 240,
    FM_ARP_RATE_MIN = 0,
    FM_ARP_RATE_MAX = 7,
    FM_ARP_CLOCK_INTERNAL = 0,
    FM_ARP_CLOCK_MIDI = 1,
    FM_ARP_TYPE_UP = 0,
    FM_ARP_TYPE_DOWN = 1,
    FM_ARP_TYPE_PINGPONG = 2,
    FM_ARP_TYPE_RANDOM = 3
};

typedef void (*FmArpNoteCallback)(void *context, int note);
typedef void (*FmArpSilenceCallback)(void *context);

typedef struct {
    FmArpNoteCallback note;
    FmArpSilenceCallback silence;
    void *context;
} FmArpOutput;

typedef struct {
    uint8_t held[FM_ARP_NOTE_COUNT];
    uint16_t held_count;
    uint8_t active;
    uint8_t clock_running;
    uint8_t note_valid;
    uint8_t index;
    uint8_t ping_direction;
    uint16_t clock_pulses;
    uint32_t internal_phase_q16;
    uint32_t rng;
    uint32_t steps;
    uint8_t last_random;
    int16_t note;
    uint16_t tempo;
    uint8_t clock_source;
    uint8_t clock_rate;
    uint8_t type;
    FmArpOutput output;
} FmArpeggiator;

static inline uint16_t fm_arp_held_count(const FmArpeggiator *arp)
{
    return arp ? arp->held_count : 0u;
}

static inline int fm_arp_last_held(const FmArpeggiator *arp)
{
    return arp && arp->held_count ? arp->held[arp->held_count - 1u] : -1;
}

static inline int fm_arp_note(const FmArpeggiator *arp)
{
    return arp && arp->note_valid ? arp->note : -1;
}

static inline uint32_t fm_arp_steps(const FmArpeggiator *arp)
{
    return arp ? arp->steps : 0u;
}

static inline uint32_t fm_arp_unique_count(const FmArpeggiator *arp)
{
    uint32_t count = 0u;

    for (uint32_t index = 0; index < arp->held_count; ++index) {
        uint32_t earlier = 0u;
        while (earlier < index && arp->held[earlier] != arp->held[index])
            ++earlier;
        if (earlier == index)
            ++count;
    }
    return count;
}

static inline int fm_arp_note_at(const FmArpeggiator *arp, uint32_t ordinal)
{
    for (uint32_t index = 0; index < arp->held_count; ++index) {
        uint32_t earlier = 0u;
        uint32_t lower = 0u;
        while (earlier < index && arp->held[earlier] != arp->held[index])
            ++earlier;
        if (earlier != index)
            continue;
        for (uint32_t candidate = 0; candidate < arp->held_count;
             ++candidate) {
            if (arp->held[candidate] < arp->held[index]) {
                uint32_t prior = 0u;
                while (prior < candidate &&
                       arp->held[prior] != arp->held[candidate])
                    ++prior;
                if (prior == candidate)
                    ++lower;
            }
        }
        if (lower == ordinal)
            return arp->held[index];
    }
    return -1;
}

static inline uint32_t fm_arp_period_q16(const FmArpeggiator *arp)
{
    uint32_t quarter = (60u * 60u * 65536u) / arp->tempo;

    switch (arp->clock_rate) {
    case 0: return quarter;
    case 1: return quarter / 2u;
    case 2: return quarter / 4u;
    case 3: return quarter / 8u;
    case 4: return (quarter * 2u) / 3u;
    case 5: return quarter / 3u;
    case 6: return quarter / 6u;
    default: return quarter / 12u;
    }
}

static inline void fm_arp_silence(FmArpeggiator *arp)
{
    arp->note_valid = 0u;
    arp->note = -1;
    if (arp->output.silence)
        arp->output.silence(arp->output.context);
}

static inline void fm_arp_reset_sequence(FmArpeggiator *arp)
{
    uint32_t count = fm_arp_unique_count(arp);

    arp->ping_direction = 1u;
    arp->last_random = 0xFFu;
    arp->rng = 0x13579BDFu;
    arp->index = arp->type == FM_ARP_TYPE_DOWN && count
        ? (uint8_t)(count - 1u) : 0u;
}

static inline void fm_arp_reset_clock(FmArpeggiator *arp)
{
    arp->clock_pulses = 0u;
    arp->internal_phase_q16 = 0u;
    arp->clock_running = arp->clock_source == FM_ARP_CLOCK_INTERNAL;
}

static inline void fm_arp_trigger(FmArpeggiator *arp)
{
    uint32_t count = fm_arp_unique_count(arp);
    uint32_t ordinal;
    int note;

    if (!count) {
        fm_arp_silence(arp);
        return;
    }
    if (arp->type == FM_ARP_TYPE_RANDOM) {
        arp->rng = arp->rng * 1664525u + 1013904223u;
        /* The low bits of this LCG have short, power-of-two periods.  Use
         * the upper state bits for the note mapping so four- and eight-note
         * random patterns do not collapse into a repeating cycle. */
        ordinal = (arp->rng >> 16) % count;
        if (count > 1u && ordinal == arp->last_random)
            ordinal = (ordinal + 1u) % count;
        arp->last_random = (uint8_t)ordinal;
    } else {
        if (arp->index >= count)
            arp->index = arp->type == FM_ARP_TYPE_DOWN
                ? (uint8_t)(count - 1u) : 0u;
        ordinal = arp->index;
    }
    note = fm_arp_note_at(arp, ordinal);
    if (note < 0) {
        fm_arp_silence(arp);
        return;
    }
    arp->note = (int16_t)note;
    arp->note_valid = 1u;
    if (arp->output.note)
        arp->output.note(arp->output.context, note);
    if (arp->type == FM_ARP_TYPE_UP) {
        arp->index = (uint8_t)((arp->index + 1u) % count);
    } else if (arp->type == FM_ARP_TYPE_DOWN) {
        arp->index = arp->index ? (uint8_t)(arp->index - 1u)
            : (uint8_t)(count - 1u);
    } else if (arp->type == FM_ARP_TYPE_PINGPONG && count > 1u) {
        if (arp->ping_direction) {
            if (arp->index + 1u >= count) {
                arp->ping_direction = 0u;
                --arp->index;
            } else {
                ++arp->index;
            }
        } else if (!arp->index) {
            arp->ping_direction = 1u;
            ++arp->index;
        } else {
            --arp->index;
        }
    }
    ++arp->steps;
}

static inline void fm_arp_init(FmArpeggiator *arp, uint16_t tempo,
                               uint8_t clock_source, uint8_t clock_rate,
                               uint8_t type, FmArpOutput output)
{
    for (uint32_t index = 0; index < FM_ARP_NOTE_COUNT; ++index)
        arp->held[index] = 0u;
    arp->held_count = 0u;
    arp->active = 0u;
    arp->clock_running = 0u;
    arp->note_valid = 0u;
    arp->index = 0u;
    arp->ping_direction = 0u;
    arp->clock_pulses = 0u;
    arp->internal_phase_q16 = 0u;
    arp->rng = 0u;
    arp->steps = 0u;
    arp->last_random = 0u;
    arp->note = -1;
    arp->tempo = tempo < FM_ARP_TEMPO_MIN ? FM_ARP_TEMPO_MIN
        : tempo > FM_ARP_TEMPO_MAX ? FM_ARP_TEMPO_MAX : tempo;
    arp->clock_source = clock_source > FM_ARP_CLOCK_MIDI
        ? FM_ARP_CLOCK_INTERNAL : clock_source;
    arp->clock_rate = clock_rate > FM_ARP_RATE_MAX ? FM_ARP_RATE_MAX
        : clock_rate;
    arp->type = type > FM_ARP_TYPE_RANDOM ? FM_ARP_TYPE_UP : type;
    arp->note = -1;
    arp->last_random = 0xFFu;
    arp->output = output;
    fm_arp_reset_clock(arp);
    fm_arp_reset_sequence(arp);
}

static inline int fm_arp_note_on(FmArpeggiator *arp, int note)
{
    if (!arp || note < 0 || note >= FM_ARP_NOTE_COUNT)
        return 0;
    for (uint32_t index = 0; index < arp->held_count; ++index)
        if (arp->held[index] == (uint8_t)note)
            return 0;
    if (arp->held_count >= FM_ARP_NOTE_COUNT)
        return 0;
    arp->held[arp->held_count++] = (uint8_t)note;
    if (arp->active && !arp->note_valid && arp->clock_running)
        fm_arp_trigger(arp);
    return 1;
}

static inline int fm_arp_note_off(FmArpeggiator *arp, int note)
{
    uint32_t index = 0u;

    if (!arp || note < 0 || note >= FM_ARP_NOTE_COUNT)
        return 0;
    while (index < arp->held_count && arp->held[index] != (uint8_t)note)
        ++index;
    if (index == arp->held_count)
        return 0;
    --arp->held_count;
    for (; index < arp->held_count; ++index)
        arp->held[index] = arp->held[index + 1u];
    if (arp->active && !arp->held_count)
        fm_arp_silence(arp);
    return 1;
}

/* Prepare an internally clocked ARP for a newly pressed performance key. The
 * subsequent note-on emits the first note immediately. Keeping the reset
 * separate lets note-on remain the single output event and keeps MIDI-clock
 * transport authoritative. */
static inline void fm_arp_retrigger_from_note(FmArpeggiator *arp)
{
    if (!arp || !arp->active || arp->clock_source != FM_ARP_CLOCK_INTERNAL)
        return;
    fm_arp_reset_clock(arp);
    fm_arp_reset_sequence(arp);
}

static inline void fm_arp_start(FmArpeggiator *arp)
{
    arp->active = 1u;
    arp->steps = 0u;
    fm_arp_reset_clock(arp);
    fm_arp_reset_sequence(arp);
    if (arp->clock_running)
        fm_arp_trigger(arp);
}

static inline void fm_arp_stop(FmArpeggiator *arp)
{
    arp->active = 0u;
    fm_arp_reset_clock(arp);
    fm_arp_reset_sequence(arp);
    fm_arp_silence(arp);
}

static inline void fm_arp_panic(FmArpeggiator *arp)
{
    arp->active = 0u;
    arp->held_count = 0u;
    arp->steps = 0u;
    fm_arp_reset_clock(arp);
    fm_arp_silence(arp);
}

static inline void fm_arp_advance(FmArpeggiator *arp, uint32_t elapsed_q16)
{
    if (!arp->active || !arp->held_count) {
        if (arp->active && arp->note_valid)
            fm_arp_silence(arp);
        return;
    }
    if (arp->clock_source == FM_ARP_CLOCK_INTERNAL) {
        uint32_t period = fm_arp_period_q16(arp);
        arp->internal_phase_q16 += elapsed_q16;
        while (arp->internal_phase_q16 >= period) {
            arp->internal_phase_q16 -= period;
            fm_arp_trigger(arp);
        }
    } else if (arp->clock_running) {
        static const uint8_t divisor[] = {24u, 12u, 6u, 3u, 16u, 8u, 4u, 2u};
        uint32_t division = divisor[arp->clock_rate];
        while (arp->clock_pulses >= division) {
            arp->clock_pulses -= (uint16_t)division;
            fm_arp_trigger(arp);
        }
    }
}

/* The legacy one-frame tick remains useful to small host tests. Products with
 * a real foreground clock should use elapsed milliseconds so UI or storage
 * work cannot turn a delayed frame into permanent ARP drag. */
static inline void fm_arp_tick(FmArpeggiator *arp)
{
    fm_arp_advance(arp, 65536u);
}

static inline void fm_arp_tick_elapsed_ms(FmArpeggiator *arp,
                                          uint32_t elapsed_ms)
{
    uint64_t elapsed_q16 = (uint64_t)elapsed_ms * 60u * 65536u;
    elapsed_q16 = (elapsed_q16 + 500u) / 1000u;
    if (elapsed_q16 > 0xFFFFFFFFu)
        elapsed_q16 = 0xFFFFFFFFu;
    fm_arp_advance(arp, (uint32_t)elapsed_q16);
}

static inline void fm_arp_realtime(FmArpeggiator *arp, uint8_t status)
{
    if (!arp->active || arp->clock_source != FM_ARP_CLOCK_MIDI)
        return;
    if (status == FM_MIDI_REALTIME_CLOCK && arp->clock_running) {
        if (arp->clock_pulses < 0xFFFFu)
            ++arp->clock_pulses;
    } else if (status == FM_MIDI_REALTIME_START) {
        arp->clock_pulses = 0u;
        arp->clock_running = 1u;
        fm_arp_reset_sequence(arp);
        fm_arp_silence(arp);
    } else if (status == FM_MIDI_REALTIME_CONTINUE) {
        arp->clock_running = 1u;
    } else if (status == FM_MIDI_REALTIME_STOP) {
        arp->clock_running = 0u;
        fm_arp_silence(arp);
    }
}

static inline void fm_arp_set_tempo(FmArpeggiator *arp, uint16_t tempo)
{
    arp->tempo = tempo < FM_ARP_TEMPO_MIN ? FM_ARP_TEMPO_MIN
        : tempo > FM_ARP_TEMPO_MAX ? FM_ARP_TEMPO_MAX : tempo;
}

static inline void fm_arp_set_rate(FmArpeggiator *arp, uint8_t rate)
{
    arp->clock_rate = rate > FM_ARP_RATE_MAX ? FM_ARP_RATE_MAX : rate;
}

static inline void fm_arp_set_type(FmArpeggiator *arp, uint8_t type)
{
    arp->type = type > FM_ARP_TYPE_RANDOM ? FM_ARP_TYPE_UP : type;
    if (arp->active) {
        fm_arp_reset_sequence(arp);
        if (arp->clock_running)
            fm_arp_trigger(arp);
        else
            fm_arp_silence(arp);
    }
}

static inline void fm_arp_set_clock_source(FmArpeggiator *arp, uint8_t source)
{
    arp->clock_source = source > FM_ARP_CLOCK_MIDI
        ? FM_ARP_CLOCK_INTERNAL : source;
    fm_arp_reset_clock(arp);
    if (arp->active) {
        fm_arp_reset_sequence(arp);
        if (arp->clock_running)
            fm_arp_trigger(arp);
        else
            fm_arp_silence(arp);
    }
}

#endif
