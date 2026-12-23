/* SPDX-License-Identifier: MPL-2.0 */
#include "display.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmDisplayState state = {0};
    uint32_t signature = fm_display_signature_mix(2166136261u, 7u);

    CHECK(FM_DISPLAY_WIDTH == 240u);
    CHECK(FM_DISPLAY_HEIGHT == 240u);
    CHECK(fm_display_should_redraw(&state, signature));
    CHECK(!fm_display_should_redraw(&state, signature));
    CHECK(fm_display_should_redraw(&state, signature + 1u));
    fm_display_invalidate(&state);
    CHECK(fm_display_should_redraw(&state, signature + 1u));
    return 0;
}
