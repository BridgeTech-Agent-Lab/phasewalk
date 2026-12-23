/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_INPUT_H
#define FM1_FRAMEWORK_INPUT_H

#include <stdint.h>

#include "midi.h"
#include "note.h"

enum { FM_INPUT_MAX_TOUCH_KEYS = 32 };

typedef struct {
    uint8_t source;
    uint8_t on;
    uint8_t note;
    uint8_t velocity;
    FmNoteTransition transition;
} FmInputNoteEvent;

typedef int (*FmInputKeyToNote)(void *context, uint8_t key);

typedef struct {
    void (*note)(void *context, const FmInputNoteEvent *event);
    void (*cc)(void *context, const FmMidiMessage *message);
    void (*realtime)(void *context, uint8_t status);
    void (*panic)(void *context);
} FmInputCallbacks;

typedef struct {
    FmNoteTracker *tracker;
    FmMidiNoteRange midi_range;
    uint8_t selected_channel;
    uint8_t input_mode;
    uint8_t developer_mode;
    uint8_t touch_count;
    uint32_t touch_keys;
    int16_t touch_notes[FM_INPUT_MAX_TOUCH_KEYS];
    FmInputKeyToNote key_to_note;
    void *key_context;
    FmInputCallbacks callbacks;
    void *callback_context;
} FmInputPump;

static inline void fm_input_pump_init(
    FmInputPump *pump, FmNoteTracker *tracker, uint8_t touch_count,
    FmInputKeyToNote key_to_note, void *key_context,
    FmInputCallbacks callbacks, void *callback_context)
{
    if (!pump)
        return;
    *pump = (FmInputPump){0};
    pump->tracker = tracker;
    pump->midi_range = (FmMidiNoteRange){FM_MIDI_NOTE_MIN,
                                         FM_MIDI_NOTE_MAX};
    pump->selected_channel = FM_MIDI_CHANNEL_OMNI;
    pump->input_mode = FM_MIDI_INPUT_ALL;
    pump->touch_count = touch_count > FM_INPUT_MAX_TOUCH_KEYS
        ? FM_INPUT_MAX_TOUCH_KEYS : touch_count;
    pump->key_to_note = key_to_note;
    pump->key_context = key_context;
    pump->callbacks = callbacks;
    pump->callback_context = callback_context;
    for (uint32_t key = 0; key < FM_INPUT_MAX_TOUCH_KEYS; ++key)
        pump->touch_notes[key] = -1;
    if (tracker)
        fm_note_tracker_init(tracker);
}

static inline void fm_input_pump_set_midi_policy(
    FmInputPump *pump, FmMidiNoteRange range, uint8_t selected_channel,
    uint8_t input_mode, int developer_mode)
{
    if (!pump)
        return;
    pump->midi_range = range;
    pump->selected_channel = selected_channel;
    pump->input_mode = input_mode;
    pump->developer_mode = developer_mode ? 1u : 0u;
}

static inline void fm_input_pump_emit_note(
    FmInputPump *pump, uint8_t source, int on, int note, uint8_t velocity)
{
    FmInputNoteEvent event;

    if (!pump || !pump->tracker || note < FM_MIDI_NOTE_MIN
        || note > FM_MIDI_NOTE_MAX)
        return;
    event.source = source;
    event.on = on ? 1u : 0u;
    event.note = (uint8_t)note;
    event.velocity = velocity;
    event.transition = on
        ? fm_note_tracker_on(pump->tracker, source, (uint8_t)note)
        : fm_note_tracker_off(pump->tracker, source, (uint8_t)note);
    if (event.transition.accepted && pump->callbacks.note)
        pump->callbacks.note(pump->callback_context, &event);
}

/* Feed the current physical-key mask once per foreground/input frame. The
 * mapper is called only on a press; the resulting note is retained so an
 * octave or range change cannot redirect the later release. */
static inline void fm_input_pump_touch(FmInputPump *pump, uint32_t keys)
{
    if (!pump || !pump->key_to_note)
        return;
    for (uint32_t key = 0; key < pump->touch_count; ++key) {
        uint32_t bit = 1u << key;
        if ((keys & bit) && !(pump->touch_keys & bit)) {
            int note = pump->key_to_note(pump->key_context, (uint8_t)key);
            pump->touch_notes[key] = (int16_t)note;
            fm_input_pump_emit_note(pump, FM_NOTE_SOURCE_KEYBED, 1, note,
                                    127u);
        } else if (!(keys & bit) && (pump->touch_keys & bit)) {
            fm_input_pump_emit_note(pump, FM_NOTE_SOURCE_KEYBED, 0,
                                    pump->touch_notes[key], 0u);
            pump->touch_notes[key] = -1;
        }
    }
    pump->touch_keys = keys;
}

static inline void fm_input_pump_panic(FmInputPump *pump)
{
    if (!pump)
        return;
    if (pump->tracker)
        fm_note_tracker_panic(pump->tracker);
    for (uint32_t key = 0; key < FM_INPUT_MAX_TOUCH_KEYS; ++key)
        pump->touch_notes[key] = -1;
    if (pump->callbacks.panic)
        pump->callbacks.panic(pump->callback_context);
}

/* Feed one decoded fm1-base MIDI packet. Platform polling remains product
 * owned; this helper owns filtering, normalization, ownership, and dispatch. */
static inline int fm_input_pump_midi(
    FmInputPump *pump, uint32_t packet, uint8_t source)
{
    FmMidiMessage message;
    FmMidiNoteEvent note;

    if (!pump || !fm_midi_input_allows(pump->input_mode, source)
        || !fm_midi_decode_packet(packet, &message))
        return 0;
    if (fm_midi_is_clock(&message) || fm_midi_is_start(&message)
        || fm_midi_is_continue(&message) || fm_midi_is_stop(&message)) {
        if (pump->callbacks.realtime)
            pump->callbacks.realtime(pump->callback_context, message.status);
        return 1;
    }
    if (fm_midi_is_panic(&message)) {
        fm_input_pump_panic(pump);
        return 1;
    }
    /* Developer mode deliberately widens the note range, but it must not
     * bypass the user's selected MIDI channel. */
    if (!fm_midi_channel_allowed(message.channel, pump->selected_channel, 0))
        return 0;
    if (message.status == 0xB0u) {
        if (pump->callbacks.cc)
            pump->callbacks.cc(pump->callback_context, &message);
        return 1;
    }
    if (!fm_midi_note_event(&message, &pump->midi_range,
                            pump->selected_channel, pump->developer_mode,
                            &note))
        return 0;
    fm_input_pump_emit_note(pump, FM_NOTE_SOURCE_MIDI, note.on, note.note,
                            note.velocity);
    return 1;
}

#endif
