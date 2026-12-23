/* SPDX-License-Identifier: MPL-2.0 */
#include "cc.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    const FmControlDescriptor controls[] = {
        {7u, "SIGNED", "value", -64, 63, 0, FM_CONTROL_EDITABLE},
        {9u, "LEVEL", "value", 0, 100, 50, FM_CONTROL_EDITABLE},
        {11u, "INVALID", "value", 100, 0, 50, FM_CONTROL_EDITABLE},
    };
    const FmMidiCcRoute routes[] = {
        {74u, 7u},
        {1u, 9u},
        {2u, 11u},
    };
    FmMidiMessage message = {0xB0u, 2u, 74u, 0u};
    uint16_t control_id = 0;
    int32_t value = 0;

    CHECK(fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                 &control_id, &value));
    CHECK(control_id == 7u && value == -64);

    message.data2 = 64u;
    CHECK(fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                 &control_id, &value));
    CHECK(control_id == 7u && value == 0);

    message.data2 = 127u;
    CHECK(fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                 &control_id, &value));
    CHECK(control_id == 7u && value == 63);

    message.data1 = 1u;
    message.data2 = 64u;
    CHECK(fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                 &control_id, &value));
    CHECK(control_id == 9u && value == 50);

    message.data1 = 7u;
    CHECK(!fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                  &control_id, &value));
    message.data1 = FM_MIDI_CC_ALL_NOTES_OFF;
    CHECK(!fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                  &control_id, &value));
    message.data1 = 2u;
    CHECK(!fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                  &control_id, &value));
    message.status = 0x90u;
    message.data1 = 74u;
    CHECK(!fm_midi_cc_route_value(&message, routes, 3u, controls, 3u,
                                  &control_id, &value));
    return 0;
}
