/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_ENCODER_H
#define FM1_FRAMEWORK_ENCODER_H

#include <stdint.h>

enum {
    FM_ENCODER_IDLE_RESET_FRAMES = 1u,
    FM_ENCODER_LARGE_DELTA = 4u,
};

typedef struct {
    int8_t direction;
    uint8_t run;
    uint8_t idle;
} FmEncoderAcceleration;

/* Preserve single-detent precision while accelerating a sustained turn. A
 * direction change or one idle frame returns to fine resolution. Multi-detent
 * samples are already fast movement and pass through unchanged. */
static inline int32_t fm_encoder_accelerated_delta(
    FmEncoderAcceleration *state, int32_t delta)
{
    int direction;
    uint32_t run;
    uint32_t multiplier;

    if (!state)
        return delta;
    if (!delta)
        goto idle;
    if (delta > (int32_t)FM_ENCODER_LARGE_DELTA ||
        delta < -(int32_t)FM_ENCODER_LARGE_DELTA) {
        state->direction = 0;
        state->run = 0;
        state->idle = 0;
        return delta;
    }

    direction = delta > 0 ? 1 : -1;
    if (state->idle >= FM_ENCODER_IDLE_RESET_FRAMES ||
        state->direction != direction)
        run = 1u;
    else
        run = state->run < 255u ? state->run + 1u : 255u;
    state->direction = (int8_t)direction;
    state->run = (uint8_t)run;
    state->idle = 0;
    multiplier = run >= 4u ? 8u : run >= 3u ? 4u : run >= 2u ? 2u : 1u;
    return delta * (int32_t)multiplier;

idle:
    if (state && state->idle < FM_ENCODER_IDLE_RESET_FRAMES)
        ++state->idle;
    if (state && state->idle >= FM_ENCODER_IDLE_RESET_FRAMES) {
        state->direction = 0;
        state->run = 0;
    }
    return 0;
}

#endif
