/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_NOTE_H
#define FM1_FRAMEWORK_NOTE_H

#include <stdint.h>

enum {
    FM_NOTE_SOURCE_KEYBED = 0,
    FM_NOTE_SOURCE_MIDI = 1,
    FM_NOTE_SOURCE_COUNT = 2,
    FM_NOTE_COUNT = 128
};

typedef struct {
    uint8_t accepted;
    uint8_t became_held;
    uint8_t became_released;
} FmNoteTransition;

/* Ownership is tracked per source and per MIDI note. This deliberately does
 * not choose pitch priority or map notes to an oscillator; products decide
 * those policies after observing the transitions. */
typedef struct {
    uint8_t source_counts[FM_NOTE_SOURCE_COUNT][FM_NOTE_COUNT];
    uint16_t note_counts[FM_NOTE_COUNT];
    uint16_t held_count;
} FmNoteTracker;

static inline void fm_note_tracker_init(FmNoteTracker *tracker)
{
    if (!tracker)
        return;
    for (uint32_t source = 0; source < FM_NOTE_SOURCE_COUNT; ++source)
        for (uint32_t note = 0; note < FM_NOTE_COUNT; ++note)
            tracker->source_counts[source][note] = 0u;
    for (uint32_t note = 0; note < FM_NOTE_COUNT; ++note)
        tracker->note_counts[note] = 0u;
    tracker->held_count = 0u;
}

static inline FmNoteTransition fm_note_tracker_on(
    FmNoteTracker *tracker, uint8_t source, uint8_t note)
{
    FmNoteTransition transition = {0};

    if (!tracker || source >= FM_NOTE_SOURCE_COUNT || note >= FM_NOTE_COUNT
        || tracker->source_counts[source][note] == UINT8_MAX
        || tracker->held_count == UINT16_MAX)
        return transition;
    transition.accepted = 1u;
    transition.became_held = tracker->note_counts[note] == 0u;
    ++tracker->source_counts[source][note];
    ++tracker->note_counts[note];
    ++tracker->held_count;
    return transition;
}

static inline FmNoteTransition fm_note_tracker_off(
    FmNoteTracker *tracker, uint8_t source, uint8_t note)
{
    FmNoteTransition transition = {0};

    if (!tracker || source >= FM_NOTE_SOURCE_COUNT || note >= FM_NOTE_COUNT
        || !tracker->source_counts[source][note]
        || !tracker->note_counts[note] || !tracker->held_count)
        return transition;
    transition.accepted = 1u;
    --tracker->source_counts[source][note];
    --tracker->note_counts[note];
    --tracker->held_count;
    transition.became_released = tracker->note_counts[note] == 0u;
    return transition;
}

static inline void fm_note_tracker_panic(FmNoteTracker *tracker)
{
    fm_note_tracker_init(tracker);
}

static inline int fm_note_tracker_any(const FmNoteTracker *tracker)
{
    return tracker && tracker->held_count != 0u;
}

static inline int fm_note_tracker_source_active(const FmNoteTracker *tracker,
                                                uint8_t source)
{
    if (!tracker || source >= FM_NOTE_SOURCE_COUNT)
        return 0;
    for (uint32_t note = 0; note < FM_NOTE_COUNT; ++note)
        if (tracker->source_counts[source][note])
            return 1;
    return 0;
}

static inline int fm_note_tracker_note_active(const FmNoteTracker *tracker,
                                              uint8_t note)
{
    return tracker && note < FM_NOTE_COUNT && tracker->note_counts[note] != 0u;
}

#endif
