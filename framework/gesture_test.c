/* SPDX-License-Identifier: MPL-2.0 */
#include "gesture.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmGestureRouter router = {0};
    FmGestureEvents events;

    events = fm_gesture_update(&router, 0u, 3u);
    CHECK(!events.pressed && !events.released &&
          !events.short_press && !events.long_press);
    events = fm_gesture_update(&router, 1u, 3u);
    CHECK(events.pressed == 1u && !events.long_press);
    events = fm_gesture_update(&router, 1u, 3u);
    CHECK(!events.long_press);
    events = fm_gesture_update(&router, 1u, 3u);
    CHECK(events.long_press == 1u);
    events = fm_gesture_update(&router, 1u, 3u);
    CHECK(!events.long_press);
    events = fm_gesture_update(&router, 0u, 3u);
    CHECK(events.released == 1u && !events.short_press);

    events = fm_gesture_update(&router, 2u, 3u);
    CHECK(events.pressed == 2u);
    events = fm_gesture_update(&router, 0u, 3u);
    CHECK(events.released == 2u && events.short_press == 2u);
    return 0;
}
