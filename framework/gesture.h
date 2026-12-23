/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_GESTURE_H
#define FM1_FRAMEWORK_GESTURE_H

#include <stdint.h>

enum { FM_GESTURE_MAX_BUTTONS = 32u };

typedef struct {
    uint32_t previous;
    uint32_t long_fired;
    uint16_t held_frames[FM_GESTURE_MAX_BUTTONS];
} FmGestureRouter;

typedef struct {
    uint32_t pressed;
    uint32_t released;
    uint32_t short_press;
    uint32_t long_press;
} FmGestureEvents;

/* Update one router per foreground frame. A long press is emitted once when
 * the threshold is reached; release then clears the gesture without also
 * emitting a short press. A release before the threshold emits short_press. */
static inline FmGestureEvents fm_gesture_update(
    FmGestureRouter *router, uint32_t buttons, uint16_t long_press_frames)
{
    FmGestureEvents events = {0};
    uint32_t threshold = long_press_frames ? long_press_frames : 1u;

    if (!router)
        return events;

    events.pressed = buttons & ~router->previous;
    events.released = router->previous & ~buttons;
    for (uint32_t index = 0; index < FM_GESTURE_MAX_BUTTONS; ++index) {
        uint32_t bit = 1u << index;
        if (buttons & bit) {
            if (router->held_frames[index] < threshold)
                ++router->held_frames[index];
            if (router->held_frames[index] >= threshold &&
                !(router->long_fired & bit)) {
                router->long_fired |= bit;
                events.long_press |= bit;
            }
        } else if (events.released & bit) {
            if (!(router->long_fired & bit))
                events.short_press |= bit;
            router->held_frames[index] = 0;
            router->long_fired &= ~bit;
        }
    }
    router->previous = buttons;
    return events;
}

#endif
