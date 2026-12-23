/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_CC_H
#define FM1_FRAMEWORK_CC_H

#include <stdint.h>

#include "control.h"
#include "midi.h"

/* CC numbers 120..127 are reserved for channel-mode messages, including
 * All Sound Off and All Notes Off. Keep them out of product parameter maps so
 * a new synth cannot accidentally consume a panic control. */
enum { FM_MIDI_CC_PARAMETER_MAX = 119u };

typedef struct {
    uint8_t number;
    uint16_t control_id;
} FmMidiCcRoute;

/* Map one declared absolute MIDI CC to a product-owned control. The helper
 * returns the control id and scaled value; the product remains responsible
 * for applying the value to audio state, marking settings dirty, and saving
 * it when appropriate. Channel and source filtering happen before this
 * helper, in FmInputPump. */
static inline int fm_midi_cc_route_value(
    const FmMidiMessage *message, const FmMidiCcRoute *routes,
    uint32_t route_count, const FmControlDescriptor *controls,
    uint32_t control_count, uint16_t *control_id, int32_t *value)
{
    const FmMidiCcRoute *route = 0;
    const FmControlDescriptor *control;
    uint32_t span;
    uint32_t whole;
    uint32_t remainder;
    uint32_t scaled;
    int64_t mapped;

    if (!message || !routes || !route_count || !controls || !control_id ||
        !value || message->status != 0xB0u ||
        message->data1 > FM_MIDI_CC_PARAMETER_MAX)
        return 0;

    for (uint32_t index = 0; index < route_count; ++index) {
        if (routes[index].number == message->data1) {
            route = &routes[index];
            break;
        }
    }
    if (!route)
        return 0;

    control = fm_control_find(controls, control_count, route->control_id);
    if (!control || control->maximum < control->minimum)
        return 0;

    /* Use 32-bit division only. The quotient/remainder form avoids target
     * compiler runtime helpers while preserving inclusive endpoints. */
    span = (uint32_t)control->maximum - (uint32_t)control->minimum;
    whole = span / 127u;
    remainder = span % 127u;
    scaled = whole * message->data2 +
        (remainder * message->data2 + 63u) / 127u;
    mapped = (int64_t)control->minimum + (int64_t)scaled;
    if (mapped < control->minimum || mapped > control->maximum)
        return 0;

    *control_id = route->control_id;
    *value = (int32_t)mapped;
    return 1;
}

#endif
