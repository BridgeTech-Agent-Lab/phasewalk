/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_CONTROL_H
#define FM1_FRAMEWORK_CONTROL_H

#include <stdint.h>

enum {
    FM_CONTROL_EDITABLE = 1u << 0,
    FM_CONTROL_SIGNED = 1u << 1
};

typedef struct {
    uint16_t id;
    const char *name;
    const char *unit;
    int32_t minimum;
    int32_t maximum;
    int32_t initial;
    uint32_t flags;
} FmControlDescriptor;

enum { FM_CONTROL_PICKUP_UNIT_MAX = 65535u };

/* State for a relative/absolute control takeover. Positions are Q0.16 in the
 * inclusive range 0..65535. Zero-initialize one state per bound control. */
typedef struct {
    uint16_t id;
    uint16_t previous;
    uint16_t anchor;
    int32_t expected;
    int32_t anchor_value;
    uint8_t valid;
    uint8_t caught;
} FmControlPickup;

static inline const FmControlDescriptor *fm_control_find(
    const FmControlDescriptor *controls, uint32_t count, uint16_t id)
{
    if (!controls)
        return 0;
    for (uint32_t index = 0; index < count; ++index) {
        if (controls[index].id == id)
            return &controls[index];
    }
    return 0;
}

static inline int fm_control_value_valid(const FmControlDescriptor *control,
                                         int32_t value)
{
    return control && value >= control->minimum && value <= control->maximum;
}

static inline int32_t fm_control_clamp(const FmControlDescriptor *control,
                                       int32_t value)
{
    if (!control)
        return value;
    if (value < control->minimum)
        return control->minimum;
    if (value > control->maximum)
        return control->maximum;
    return value;
}

static inline void fm_control_pickup_reset(FmControlPickup *pickup)
{
    if (pickup)
        *pickup = (FmControlPickup){0};
}

/* Return nonzero when the logical value changed or the physical control has
 * just crossed the recalled value. The first sample arms takeover without
 * producing a jump. A caller should pass the emitted value back as current
 * on the next sample. */
static inline int fm_control_pickup_sample(
    FmControlPickup *pickup, const FmControlDescriptor *control,
    uint32_t position, int32_t current, int32_t *value_out)
{
    int64_t span;
    uint32_t target;

    if (!pickup || !control || !value_out ||
        position > FM_CONTROL_PICKUP_UNIT_MAX ||
        !fm_control_value_valid(control, current)) {
        fm_control_pickup_reset(pickup);
        return 0;
    }

    if (!pickup->valid || pickup->id != control->id ||
        pickup->expected != current) {
        *pickup = (FmControlPickup){
            .id = control->id,
            .previous = (uint16_t)position,
            .expected = current,
            .valid = 1u,
        };
        return 0;
    }

    span = (int64_t)control->maximum - control->minimum;
    if (span <= 0) {
        *value_out = current;
        return 0;
    }
    target = (uint32_t)((((int64_t)current - control->minimum)
                         * FM_CONTROL_PICKUP_UNIT_MAX) / span);

    if (!pickup->caught) {
        int crossed = (pickup->previous <= target && position >= target) ||
                      (pickup->previous >= target && position <= target);
        pickup->previous = (uint16_t)position;
        if (!crossed)
            return 0;
        pickup->caught = 1u;
        pickup->anchor = (uint16_t)position;
        pickup->anchor_value = current;
        *value_out = current;
        return 1;
    }

    if (position == pickup->previous)
        return 0;

    {
        int64_t travel = (int64_t)position - pickup->anchor;
        int64_t moved = pickup->anchor_value +
            (travel * span) / FM_CONTROL_PICKUP_UNIT_MAX;
        int32_t value = (int32_t)moved;
        value = fm_control_clamp(control, value);
        pickup->previous = (uint16_t)position;
        pickup->expected = value;
        *value_out = value;
        if (position == 0u || position == FM_CONTROL_PICKUP_UNIT_MAX) {
            pickup->anchor = (uint16_t)position;
            pickup->anchor_value = value;
        }
        return 1;
    }
}

#endif
