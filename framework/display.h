/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_DISPLAY_H
#define FM1_FRAMEWORK_DISPLAY_H

#include <stdint.h>

enum {
    FM_DISPLAY_WIDTH = 240u,
    FM_DISPLAY_HEIGHT = 240u,
    FM_DISPLAY_SAFE_MARGIN = 4u,
};

typedef struct {
    uint32_t signature;
    uint8_t valid;
} FmDisplayState;

static inline uint32_t fm_display_signature_mix(uint32_t signature,
                                                uint32_t value)
{
    return (signature ^ value) * 16777619u;
}

/* Return nonzero when a frame should be redrawn. The caller owns the
 * signature inputs, which may include page, modal state, live values, and
 * dynamic graph samples. */
static inline int fm_display_should_redraw(FmDisplayState *state,
                                            uint32_t signature)
{
    if (!state)
        return 1;
    if (state->valid && state->signature == signature)
        return 0;
    state->signature = signature;
    state->valid = 1u;
    return 1;
}

static inline void fm_display_invalidate(FmDisplayState *state)
{
    if (state)
        state->valid = 0u;
}

#endif
