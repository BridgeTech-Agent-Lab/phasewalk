/* SPDX-License-Identifier: MPL-2.0 */
#include "note.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmNoteTracker tracker;
    FmNoteTransition transition;

    fm_note_tracker_init(&tracker);
    CHECK(!fm_note_tracker_any(&tracker));
    CHECK(!fm_note_tracker_source_active(&tracker, FM_NOTE_SOURCE_MIDI));

    transition = fm_note_tracker_on(&tracker, FM_NOTE_SOURCE_MIDI, 60u);
    CHECK(transition.accepted && transition.became_held);
    CHECK(tracker.held_count == 1u);
    CHECK(fm_note_tracker_note_active(&tracker, 60u));

    transition = fm_note_tracker_on(&tracker, FM_NOTE_SOURCE_MIDI, 60u);
    CHECK(transition.accepted && !transition.became_held);
    CHECK(tracker.held_count == 2u);
    transition = fm_note_tracker_on(&tracker, FM_NOTE_SOURCE_KEYBED, 60u);
    CHECK(transition.accepted && !transition.became_held);
    CHECK(tracker.held_count == 3u);
    CHECK(fm_note_tracker_source_active(&tracker, FM_NOTE_SOURCE_KEYBED));

    transition = fm_note_tracker_off(&tracker, FM_NOTE_SOURCE_MIDI, 60u);
    CHECK(transition.accepted && !transition.became_released);
    transition = fm_note_tracker_off(&tracker, FM_NOTE_SOURCE_MIDI, 60u);
    CHECK(transition.accepted && !transition.became_released);
    CHECK(fm_note_tracker_note_active(&tracker, 60u));
    transition = fm_note_tracker_off(&tracker, FM_NOTE_SOURCE_KEYBED, 60u);
    CHECK(transition.accepted && transition.became_released);
    CHECK(!fm_note_tracker_note_active(&tracker, 60u));
    CHECK(tracker.held_count == 0u);
    CHECK(!fm_note_tracker_off(&tracker, FM_NOTE_SOURCE_KEYBED, 60u).accepted);

    transition = fm_note_tracker_on(&tracker, FM_NOTE_SOURCE_MIDI, 36u);
    CHECK(transition.accepted && transition.became_held);
    transition = fm_note_tracker_on(&tracker, FM_NOTE_SOURCE_KEYBED, 72u);
    CHECK(transition.accepted && transition.became_held);
    CHECK(fm_note_tracker_any(&tracker));
    fm_note_tracker_panic(&tracker);
    CHECK(!fm_note_tracker_any(&tracker));
    CHECK(!fm_note_tracker_note_active(&tracker, 36u));
    CHECK(!fm_note_tracker_source_active(&tracker, FM_NOTE_SOURCE_KEYBED));
    return 0;
}
