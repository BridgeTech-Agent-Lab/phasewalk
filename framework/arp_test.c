/* SPDX-License-Identifier: MPL-2.0 */
#include <stdio.h>

#include "arp.h"

typedef struct {
    int notes[32];
    unsigned note_count;
    unsigned silences;
} Log;

static void note(void *context, int value)
{
    Log *log = context;
    if (log->note_count < sizeof log->notes / sizeof log->notes[0])
        log->notes[log->note_count++] = value;
}

static void silence(void *context)
{
    Log *log = context;
    ++log->silences;
}

static int check(int condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        return 0;
    }
    return 1;
}

static void tick_steps(FmArpeggiator *arp, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        fm_arp_tick(arp);
}

static int check_random_note_counts(void)
{
    for (unsigned count = 2u; count <= 8u; ++count) {
        Log log = {0};
        FmArpOutput output = {note, silence, &log};
        FmArpeggiator random;

        fm_arp_init(&random, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                    FM_ARP_TYPE_RANDOM, output);
        for (unsigned index = 0; index < count; ++index)
            fm_arp_note_on(&random, (int)(60u + index));
        fm_arp_start(&random);
        for (unsigned index = 0; index < count * 2u - 1u; ++index)
            tick_steps(&random, 15u);
        if (!check(log.note_count == count * 2u,
                   "random pattern produces the requested test steps"))
            return 0;
        for (unsigned index = 0; index < log.note_count; ++index)
            if (!check(log.notes[index] >= 60 &&
                       log.notes[index] < (int)(60u + count),
                       "random pattern stays within held notes"))
                return 0;
        for (unsigned index = 1; index < log.note_count; ++index)
            if (!check(log.notes[index] != log.notes[index - 1u],
                       "random pattern avoids immediate repeats"))
                return 0;
        if (count == 2u) {
            if (!check(log.notes[0] != log.notes[1] &&
                       log.notes[1] != log.notes[2] &&
                       log.notes[0] == log.notes[2],
                       "two-note random pattern alternates by design"))
                return 0;
        } else if (count >= 4u) {
            int same_cycle = 1;
            for (unsigned index = 0; index < count; ++index)
                if (log.notes[index] != log.notes[index + count])
                    same_cycle = 0;
            if (!check(!same_cycle,
                       "random pattern avoids a short count-sized cycle"))
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    Log log = {0};
    FmArpOutput output = {note, silence, &log};
    FmArpeggiator arp;
    Log timed_log = {0};
    FmArpOutput timed_output = {note, silence, &timed_log};
    FmArpeggiator timed;

    fm_arp_init(&timed, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                FM_ARP_TYPE_UP, timed_output);
    fm_arp_note_on(&timed, 60);
    fm_arp_note_on(&timed, 64);
    fm_arp_start(&timed);
    fm_arp_tick_elapsed_ms(&timed, 249u);
    if (!check(fm_arp_steps(&timed) == 1u,
               "elapsed clock preserves a not-yet-due step"))
        return 1;
    fm_arp_tick_elapsed_ms(&timed, 1u);
    if (!check(fm_arp_steps(&timed) == 2u && timed_log.notes[1] == 64,
               "elapsed clock advances at the real-time period"))
        return 1;

    FmArpeggiator keyed;
    Log keyed_log = {0};
    FmArpOutput keyed_output = {note, silence, &keyed_log};
    fm_arp_init(&keyed, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                FM_ARP_TYPE_UP, keyed_output);
    fm_arp_start(&keyed);
    fm_arp_retrigger_from_note(&keyed);
    fm_arp_note_on(&keyed, 60);
    if (!check(fm_arp_steps(&keyed) == 1u && keyed_log.notes[0] == 60,
               "first key retriggers an internal ARP immediately"))
        return 1;
    fm_arp_tick_elapsed_ms(&keyed, 249u);
    if (!check(fm_arp_steps(&keyed) == 1u,
               "key retrigger preserves the internal phase"))
        return 1;
    fm_arp_retrigger_from_note(&keyed);
    fm_arp_note_on(&keyed, 64);
    if (!check(fm_arp_steps(&keyed) == 1u,
               "adding a chord note does not restart the pattern"))
        return 1;

    FmArpeggiator midi_keyed;
    Log midi_keyed_log = {0};
    FmArpOutput midi_keyed_output = {note, silence, &midi_keyed_log};
    fm_arp_init(&midi_keyed, 120u, FM_ARP_CLOCK_MIDI, 1u,
                FM_ARP_TYPE_UP, midi_keyed_output);
    fm_arp_start(&midi_keyed);
    fm_arp_note_on(&midi_keyed, 60);
    fm_arp_retrigger_from_note(&midi_keyed);
    if (!check(fm_arp_steps(&midi_keyed) == 0u && !midi_keyed_log.note_count,
               "MIDI clock remains transport-controlled"))
        return 1;

    FmArpeggiator quiet;
    Log quiet_log = {0};
    FmArpOutput quiet_output = {note, silence, &quiet_log};
    fm_arp_init(&quiet, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                FM_ARP_TYPE_UP, quiet_output);
    fm_arp_start(&quiet);
    unsigned initial_silences = quiet_log.silences;
    fm_arp_tick_elapsed_ms(&quiet, 100u);
    fm_arp_tick_elapsed_ms(&quiet, 100u);
    if (!check(quiet_log.silences == initial_silences,
               "empty ARP does not repeat silence callbacks"))
        return 1;

    fm_arp_init(&arp, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                FM_ARP_TYPE_UP, output);
    fm_arp_note_on(&arp, 60);
    fm_arp_note_on(&arp, 64);
    fm_arp_start(&arp);
    if (!check(log.notes[0] == 60 && fm_arp_steps(&arp) == 1u,
               "internal clock starts on the lowest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[1] == 64 && fm_arp_steps(&arp) == 2u,
               "internal clock advances at the selected division"))
        return 1;

    fm_arp_set_type(&arp, FM_ARP_TYPE_DOWN);
    if (!check(log.notes[2] == 64, "down pattern starts at the highest note"))
        return 1;
    fm_arp_set_type(&arp, FM_ARP_TYPE_PINGPONG);
    if (!check(log.notes[3] == 60, "ping-pong resets at the lowest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[4] == 64, "ping-pong rises to the highest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[5] == 60, "ping-pong reverses without endpoint repeats"))
        return 1;

    fm_arp_set_type(&arp, FM_ARP_TYPE_RANDOM);
    unsigned random_start = log.note_count;
    for (unsigned i = 0; i < 6u; ++i)
        tick_steps(&arp, 15u);
    for (unsigned i = random_start; i < log.note_count; ++i)
        if (!check(log.notes[i] == 60 || log.notes[i] == 64,
                   "random pattern stays within held notes"))
            return 1;
    for (unsigned i = random_start + 1u; i < log.note_count; ++i)
        if (!check(log.notes[i] != log.notes[i - 1u],
                   "random pattern avoids immediate repeats"))
            return 1;
    if (!check_random_note_counts())
        return 1;

    unsigned midi_start = log.note_count;
    fm_arp_stop(&arp);
    fm_arp_set_clock_source(&arp, FM_ARP_CLOCK_MIDI);
    fm_arp_start(&arp);
    if (!check(log.note_count == midi_start, "MIDI clock waits for transport"))
        return 1;
    fm_arp_realtime(&arp, FM_MIDI_REALTIME_START);
    for (unsigned i = 0; i < 12u; ++i)
        fm_arp_realtime(&arp, FM_MIDI_REALTIME_CLOCK);
    fm_arp_tick(&arp);
    if (!check(fm_arp_note(&arp) >= 0 && fm_arp_steps(&arp) == 1u,
               "MIDI clock triggers after the selected pulse division"))
        return 1;
    fm_arp_realtime(&arp, FM_MIDI_REALTIME_STOP);
    if (!check(fm_arp_note(&arp) < 0, "MIDI stop silences the arpeggiator"))
        return 1;

    fm_arp_panic(&arp);
    return check(fm_arp_held_count(&arp) == 0u && log.silences > 0u,
                 "panic clears held notes and output") ? 0 : 1;
}
