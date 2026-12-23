/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_MIDI_H
#define FM1_FRAMEWORK_MIDI_H

#include <stdint.h>

enum {
    FM_MIDI_NOTE_MIN = 0,
    FM_MIDI_NOTE_MAX = 127,
    FM_MIDI_CHANNEL_OMNI = 0xFF,
    FM_MIDI_INPUT_ALL = 0,
    FM_MIDI_INPUT_OFF = 1,
    FM_MIDI_INPUT_USB = 2,
    FM_MIDI_INPUT_TRS = 3,
    FM_MIDI_SOURCE_USB = 0,
    FM_MIDI_SOURCE_TRS = 1,
    FM_MIDI_SOURCE_UNKNOWN = 0xFF,
    FM_MIDI_CC_ALL_SOUND_OFF = 120,
    FM_MIDI_CC_ALL_NOTES_OFF = 123,
    FM_MIDI_REALTIME_CLOCK = 0xF8,
    FM_MIDI_REALTIME_START = 0xFA,
    FM_MIDI_REALTIME_CONTINUE = 0xFB,
    FM_MIDI_REALTIME_STOP = 0xFC
};

typedef struct {
    uint8_t minimum;
    uint8_t maximum;
} FmMidiNoteRange;

typedef struct {
    uint8_t status;
    uint8_t channel;
    uint8_t data1;
    uint8_t data2;
} FmMidiMessage;

typedef struct {
    uint8_t on;
    uint8_t note;
    uint8_t velocity;
    uint8_t channel;
} FmMidiNoteEvent;

/* Source selection deliberately uses framework-neutral source identifiers.
 * Product code maps the platform's PORT_* value before calling this helper;
 * Bluetooth is reserved for a future Foundation generation. */
static inline int fm_midi_input_allows(uint8_t input_mode, uint8_t source)
{
    if (input_mode == FM_MIDI_INPUT_OFF ||
        source == FM_MIDI_SOURCE_UNKNOWN)
        return 0;
    if (input_mode == FM_MIDI_INPUT_ALL)
        return source == FM_MIDI_SOURCE_USB || source == FM_MIDI_SOURCE_TRS;
    if (input_mode == FM_MIDI_INPUT_USB)
        return source == FM_MIDI_SOURCE_USB;
    if (input_mode == FM_MIDI_INPUT_TRS)
        return source == FM_MIDI_SOURCE_TRS;
    return 0;
}

/* fm1-base presents a short MIDI message in a packed word with the status
 * byte at bits 8..15 and the two data bytes at bits 16..31. */
static inline int fm_midi_decode_packet(uint32_t packet, FmMidiMessage *message)
{
    uint8_t status = (uint8_t)((packet >> 8) & 0xFFu);

    if (!message || status < 0x80u
        || (status >= 0xF0u && status < 0xF8u))
        return 0;
    message->status = status >= 0xF8u ? status : status & 0xF0u;
    message->channel = status & 0x0Fu;
    message->data1 = (uint8_t)((packet >> 16) & 0x7Fu);
    message->data2 = (uint8_t)((packet >> 24) & 0x7Fu);
    return 1;
}

static inline int fm_midi_is_clock(const FmMidiMessage *message)
{
    return message && message->status == FM_MIDI_REALTIME_CLOCK;
}

static inline int fm_midi_is_start(const FmMidiMessage *message)
{
    return message && message->status == FM_MIDI_REALTIME_START;
}

static inline int fm_midi_is_continue(const FmMidiMessage *message)
{
    return message && message->status == FM_MIDI_REALTIME_CONTINUE;
}

static inline int fm_midi_is_stop(const FmMidiMessage *message)
{
    return message && message->status == FM_MIDI_REALTIME_STOP;
}

static inline int fm_midi_is_panic(const FmMidiMessage *message)
{
    return message && message->status == 0xB0u
        && (message->data1 == FM_MIDI_CC_ALL_SOUND_OFF
            || message->data1 == FM_MIDI_CC_ALL_NOTES_OFF);
}

/* Product code supplies its normal musical range. Developer mode bypasses
 * that product range while retaining the MIDI protocol's 0..127 boundary. */
static inline int fm_midi_note_allowed(uint8_t note,
                                       const FmMidiNoteRange *range,
                                       int developer_mode)
{
    if (note > FM_MIDI_NOTE_MAX)
        return 0;
    if (developer_mode)
        return 1;
    return range && range->minimum <= range->maximum &&
        note >= range->minimum && note <= range->maximum;
}

/* Channels are zero-based here, matching the decoded MIDI status nibble.
 * Product UI may present them as one-based values to users. */
static inline int fm_midi_channel_allowed(uint8_t channel,
                                          uint8_t selected_channel,
                                          int developer_mode)
{
    if (channel > 15u)
        return 0;
    if (developer_mode || selected_channel == FM_MIDI_CHANNEL_OMNI)
        return 1;
    return selected_channel <= 15u && channel == selected_channel;
}

/* Normalize both MIDI note-off messages and velocity-zero note-on messages.
 * The caller still owns the resulting note's pitch, gate, and priority policy. */
static inline int fm_midi_note_event(const FmMidiMessage *message,
                                     const FmMidiNoteRange *range,
                                     uint8_t selected_channel,
                                     int developer_mode,
                                     FmMidiNoteEvent *event)
{
    if (!message || !event
        || (message->status != 0x80u && message->status != 0x90u)
        || !fm_midi_note_allowed(message->data1, range, developer_mode)
        || !fm_midi_channel_allowed(message->channel, selected_channel,
                                    developer_mode))
        return 0;
    event->on = message->status == 0x90u && message->data2 != 0u;
    event->note = message->data1;
    event->velocity = message->data2;
    event->channel = message->channel;
    return 1;
}

#endif
