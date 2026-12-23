/* SPDX-License-Identifier: MPL-2.0 */
#include "midi.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    const FmMidiNoteRange low_range = {36u, 55u};
    FmMidiMessage message;
    FmMidiNoteEvent event;

    CHECK(fm_midi_input_allows(FM_MIDI_INPUT_ALL, FM_MIDI_SOURCE_USB));
    CHECK(fm_midi_input_allows(FM_MIDI_INPUT_ALL, FM_MIDI_SOURCE_TRS));
    CHECK(!fm_midi_input_allows(FM_MIDI_INPUT_ALL,
                                FM_MIDI_SOURCE_UNKNOWN));
    CHECK(!fm_midi_input_allows(FM_MIDI_INPUT_OFF, FM_MIDI_SOURCE_USB));
    CHECK(fm_midi_input_allows(FM_MIDI_INPUT_USB, FM_MIDI_SOURCE_USB));
    CHECK(!fm_midi_input_allows(FM_MIDI_INPUT_USB, FM_MIDI_SOURCE_TRS));
    CHECK(fm_midi_input_allows(FM_MIDI_INPUT_TRS, FM_MIDI_SOURCE_TRS));
    CHECK(!fm_midi_input_allows(FM_MIDI_INPUT_TRS, FM_MIDI_SOURCE_USB));

    CHECK(fm_midi_note_allowed(36u, &low_range, 0));
    CHECK(fm_midi_note_allowed(55u, &low_range, 0));
    CHECK(!fm_midi_note_allowed(35u, &low_range, 0));
    CHECK(!fm_midi_note_allowed(56u, &low_range, 0));
    CHECK(fm_midi_note_allowed(0u, &low_range, 1));
    CHECK(fm_midi_note_allowed(127u, &low_range, 1));
    CHECK(!fm_midi_note_allowed(128u, &low_range, 1));
    CHECK(fm_midi_channel_allowed(3u, 3u, 0));
    CHECK(!fm_midi_channel_allowed(4u, 3u, 0));
    CHECK(fm_midi_channel_allowed(15u, FM_MIDI_CHANNEL_OMNI, 0));
    CHECK(fm_midi_channel_allowed(15u, 3u, 1));
    CHECK(!fm_midi_channel_allowed(16u, FM_MIDI_CHANNEL_OMNI, 1));
    CHECK(fm_midi_decode_packet((uint32_t)FM_MIDI_REALTIME_CLOCK << 8,
                                &message));
    CHECK(fm_midi_is_clock(&message));
    CHECK(fm_midi_decode_packet((uint32_t)FM_MIDI_REALTIME_START << 8,
                                &message));
    CHECK(fm_midi_is_start(&message));
    CHECK(fm_midi_decode_packet((uint32_t)FM_MIDI_REALTIME_STOP << 8,
                                &message));
    CHECK(fm_midi_is_stop(&message));
    message.status = 0x90u;
    message.channel = 3u;
    message.data1 = 48u;
    message.data2 = 96u;
    CHECK(fm_midi_note_event(&message, &low_range, 3u, 0, &event));
    CHECK(event.on && event.note == 48u && event.velocity == 96u);
    message.data2 = 0u;
    CHECK(fm_midi_note_event(&message, &low_range, 3u, 0, &event));
    CHECK(!event.on && event.note == 48u);
    message.status = 0x80u;
    message.data2 = 64u;
    CHECK(fm_midi_note_event(&message, &low_range, 3u, 0, &event));
    CHECK(!event.on && event.note == 48u);
    message.channel = 4u;
    CHECK(!fm_midi_note_event(&message, &low_range, 3u, 0, &event));
    message.channel = 3u;
    message.data1 = 35u;
    CHECK(!fm_midi_note_event(&message, &low_range, 3u, 0, &event));
    return 0;
}
