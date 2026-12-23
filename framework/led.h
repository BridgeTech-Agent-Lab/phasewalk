/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_LED_H
#define FM1_FRAMEWORK_LED_H

#include <stdint.h>

typedef struct {
    uint32_t bright_buttons;
    uint32_t dim_buttons;
    uint32_t mid_buttons;
    uint32_t bright_keys;
    uint32_t dim_keys;
    uint32_t mid_keys;
    uint32_t physical_keys;
    uint32_t midi_keys;
    uint8_t enabled;
} FmLedFrame;

/* Compose a product policy into the four masks expected by fm1-base's LED
 * driver. Physical and MIDI key ownership remain separate in the frame even
 * though the default visual policy combines them for brightness. */
static inline void fm_led_compose(FmLedFrame *frame,
                                  uint32_t all_buttons, uint32_t all_keys,
                                  uint32_t bright_buttons,
                                  uint32_t physical_keys, uint32_t midi_keys,
                                  int background_glow)
{
    uint32_t bright_keys;

    if (!frame)
        return;
    bright_buttons &= all_buttons;
    physical_keys &= all_keys;
    midi_keys &= all_keys;
    bright_keys = physical_keys | midi_keys;
    frame->bright_buttons = bright_buttons;
    frame->dim_buttons = background_glow
        ? all_buttons & ~bright_buttons : 0u;
    frame->mid_buttons = 0u;
    frame->bright_keys = bright_keys;
    frame->dim_keys = background_glow ? all_keys & ~bright_keys : 0u;
    frame->mid_keys = 0u;
    frame->physical_keys = physical_keys;
    frame->midi_keys = midi_keys;
    frame->enabled = 1u;
}

/* Show directional position within a product-owned lower/upper range. The
 * lower indicator strengthens as the value moves lower, and the upper
 * indicator strengthens as it moves higher. The masks are generic: Foundation
 * can pass octave buttons, NRDLR can pass parts buttons, and another product
 * can opt out. */
static inline void fm_led_range_indicate(FmLedFrame *frame, int32_t current,
                                         int32_t minimum, int32_t maximum,
                                         uint32_t lower_button,
                                         uint32_t upper_button)
{
    uint32_t directional;
    int32_t lower_position;
    int32_t upper_position;

    if (!frame || minimum > maximum)
        return;
    if (current < minimum)
        current = minimum;
    if (current > maximum)
        current = maximum;
    directional = lower_button | upper_button;
    frame->bright_buttons &= ~directional;
    frame->mid_buttons &= ~directional;
    frame->dim_buttons &= ~directional;
    lower_position = maximum - current;
    upper_position = current - minimum;
    if (lower_position >= 3)
        frame->bright_buttons |= lower_button;
    else if (lower_position == 2)
        frame->mid_buttons |= lower_button;
    else if (lower_position == 1)
        frame->dim_buttons |= lower_button;
    if (upper_position >= 3)
        frame->bright_buttons |= upper_button;
    else if (upper_position == 2)
        frame->mid_buttons |= upper_button;
    else if (upper_position == 1)
        frame->dim_buttons |= upper_button;
}

#endif
