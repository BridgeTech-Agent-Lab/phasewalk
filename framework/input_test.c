/* SPDX-License-Identifier: MPL-2.0 */
#include "input.h"

#include <stddef.h>

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

typedef struct {
    int note_events;
    int last_note;
    uint8_t last_source;
    uint8_t last_on;
    uint8_t last_became_held;
    uint8_t last_became_released;
    int cc_events;
    uint8_t cc_number;
    uint8_t cc_value;
    int realtime_events;
    uint8_t realtime_status;
    int panics;
} TestLog;

static int key_to_note(void *context, uint8_t key)
{
    (void)context;
    return 36 + key;
}

static void note(void *context, const FmInputNoteEvent *event)
{
    TestLog *log = context;
    ++log->note_events;
    log->last_note = event->note;
    log->last_source = event->source;
    log->last_on = event->on;
    log->last_became_held = event->transition.became_held;
    log->last_became_released = event->transition.became_released;
}

static void cc(void *context, const FmMidiMessage *message)
{
    TestLog *log = context;
    ++log->cc_events;
    log->cc_number = message->data1;
    log->cc_value = message->data2;
}

static void realtime(void *context, uint8_t status)
{
    TestLog *log = context;
    ++log->realtime_events;
    log->realtime_status = status;
}

static void panic(void *context)
{
    ++((TestLog *)context)->panics;
}

int main(void)
{
    FmNoteTracker tracker;
    FmInputPump pump;
    TestLog log = {0};
    FmInputCallbacks callbacks = {note, cc, realtime, panic};

    fm_input_pump_init(&pump, &tracker, 4u, key_to_note, NULL,
                       callbacks, &log);
    CHECK(!fm_note_tracker_any(&tracker));

    fm_input_pump_touch(&pump, 1u);
    CHECK(log.note_events == 1 && log.last_note == 36
          && log.last_source == FM_NOTE_SOURCE_KEYBED
          && log.last_on && log.last_became_held);
    fm_input_pump_touch(&pump, 1u);
    CHECK(log.note_events == 1);

    CHECK(fm_input_pump_midi(&pump, 0x643C9000u, FM_MIDI_SOURCE_USB));
    CHECK(log.note_events == 2 && log.last_note == 60
          && log.last_became_held);
    CHECK(fm_input_pump_midi(&pump, 0x643C9000u, FM_MIDI_SOURCE_USB));
    CHECK(log.note_events == 3 && !log.last_became_held);
    CHECK(fm_note_tracker_note_active(&tracker, 60u));

    fm_input_pump_touch(&pump, 0u);
    CHECK(log.last_note == 36 && !log.last_on && log.last_became_released);
    CHECK(fm_input_pump_midi(&pump, 0x003C8000u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 60 && !log.last_on && !log.last_became_released);
    CHECK(fm_input_pump_midi(&pump, 0x003C8000u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 60 && !log.last_on && log.last_became_released);

    CHECK(fm_input_pump_midi(&pump, 0x7F4AB000u, FM_MIDI_SOURCE_USB));
    CHECK(log.cc_events == 1 && log.cc_number == 74u && log.cc_value == 127u);
    CHECK(fm_input_pump_midi(&pump, (uint32_t)FM_MIDI_REALTIME_START << 8,
                             FM_MIDI_SOURCE_TRS));
    CHECK(log.realtime_events == 1
          && log.realtime_status == FM_MIDI_REALTIME_START);

    pump.input_mode = FM_MIDI_INPUT_USB;
    CHECK(!fm_input_pump_midi(&pump, 0x643C9000u, FM_MIDI_SOURCE_TRS));
    CHECK(fm_input_pump_midi(&pump, 0x643C9000u, FM_MIDI_SOURCE_USB));
    CHECK(fm_note_tracker_any(&tracker));
    CHECK(fm_input_pump_midi(&pump, 0x007BB000u, FM_MIDI_SOURCE_USB));
    CHECK(log.panics == 1 && !fm_note_tracker_any(&tracker));

    fm_input_pump_touch(&pump, 1u);
    CHECK(log.last_note == 36 && log.last_became_held);
    CHECK(fm_input_pump_midi(&pump, 0x64249000u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 36 && !log.last_became_held);
    fm_input_pump_touch(&pump, 0u);
    CHECK(log.last_note == 36 && !log.last_became_released);
    CHECK(fm_input_pump_midi(&pump, 0x00248000u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 36 && log.last_became_released);

    fm_input_pump_set_midi_policy(
        &pump, (FmMidiNoteRange){60u, 60u}, 1u, FM_MIDI_INPUT_USB, 1);
    CHECK(!fm_input_pump_midi(&pump, 0x643C9000u, FM_MIDI_SOURCE_USB));
    CHECK(fm_input_pump_midi(&pump, 0x643C9100u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 60 && log.last_became_held);
    CHECK(fm_input_pump_midi(&pump, 0x003C8100u, FM_MIDI_SOURCE_USB));
    CHECK(log.last_note == 60 && log.last_became_released);

    return 0;
}
