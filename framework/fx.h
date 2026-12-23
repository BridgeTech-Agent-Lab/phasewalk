/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_FX_H
#define FM1_FRAMEWORK_FX_H

#include <stdint.h>

#include "control.h"

enum {
    FM_FX_MAX_EFFECTS = 8u,
    FM_FX_PARAMETER_COUNT = 4u
};

/* Product-owned metadata for one effect. The descriptor does not implement
 * audio processing; it defines the name and four user-facing control slots
 * that an instrument may connect to its DSP. */
typedef struct {
    uint16_t id;
    const char *name;
    uint8_t parameter_count;
    const FmControlDescriptor *parameters;
} FmFxDescriptor;

typedef struct {
    const FmFxDescriptor *descriptor;
    int32_t values[FM_FX_PARAMETER_COUNT];
    uint8_t enabled;
} FmFxInstance;

typedef struct {
    FmFxInstance effects[FM_FX_MAX_EFFECTS];
    uint8_t effect_count;
    uint8_t selected;
    uint8_t active;
} FmFxShell;

static inline void fm_fx_shell_init(FmFxShell *shell)
{
    if (shell)
        *shell = (FmFxShell){0};
}

/* Register a descriptor and copy its declared defaults into the shell. The
 * descriptor and parameter array remain owned by the product and must remain
 * valid while the shell is in use. */
static inline int fm_fx_shell_register(FmFxShell *shell,
                                       const FmFxDescriptor *descriptor)
{
    FmFxInstance *instance;

    if (!shell || !descriptor || !descriptor->name ||
        descriptor->parameter_count > FM_FX_PARAMETER_COUNT ||
        (descriptor->parameter_count && !descriptor->parameters) ||
        shell->effect_count >= FM_FX_MAX_EFFECTS)
        return 0;

    instance = &shell->effects[shell->effect_count++];
    instance->descriptor = descriptor;
    instance->enabled = 0u;
    for (uint32_t parameter = 0; parameter < FM_FX_PARAMETER_COUNT;
         ++parameter) {
        instance->values[parameter] = parameter < descriptor->parameter_count
            ? fm_control_clamp(&descriptor->parameters[parameter],
                               descriptor->parameters[parameter].initial)
            : 0;
    }
    return 1;
}

static inline void fm_fx_shell_enter(FmFxShell *shell)
{
    if (shell && shell->effect_count)
        shell->active = 1u;
}

static inline void fm_fx_shell_exit(FmFxShell *shell)
{
    if (shell)
        shell->active = 0u;
}

static inline int fm_fx_shell_is_active(const FmFxShell *shell)
{
    return shell && shell->active;
}

static inline void fm_fx_shell_cycle(FmFxShell *shell)
{
    if (!shell || !shell->effect_count)
        return;
    shell->selected = (uint8_t)((shell->selected + 1u) % shell->effect_count);
}

static inline void fm_fx_shell_select(FmFxShell *shell, uint32_t selected)
{
    if (!shell || !shell->effect_count || selected >= shell->effect_count)
        return;
    shell->selected = (uint8_t)selected;
}

static inline const FmFxDescriptor *fm_fx_shell_selected(
    const FmFxShell *shell)
{
    if (!shell || !shell->effect_count || shell->selected >= shell->effect_count)
        return 0;
    return shell->effects[shell->selected].descriptor;
}

static inline int32_t fm_fx_shell_value(const FmFxShell *shell,
                                        uint32_t parameter)
{
    if (!shell || !shell->effect_count || parameter >= FM_FX_PARAMETER_COUNT)
        return 0;
    return shell->effects[shell->selected].values[parameter];
}

static inline int fm_fx_shell_enabled(const FmFxShell *shell)
{
    if (!shell || !shell->effect_count || shell->selected >= shell->effect_count)
        return 0;
    return shell->effects[shell->selected].enabled != 0u;
}

static inline void fm_fx_shell_set_enabled(FmFxShell *shell, int enabled)
{
    if (!shell || !shell->effect_count || shell->selected >= shell->effect_count)
        return;
    shell->effects[shell->selected].enabled = enabled ? 1u : 0u;
}

/* Adjust one of the four routed K-encoder parameters. Returns nonzero when
 * the selected value changed. Products apply the resulting value to their
 * own DSP state; the shell itself remains audio-neutral. */
static inline int fm_fx_shell_adjust(FmFxShell *shell, uint32_t parameter,
                                     int32_t delta)
{
    FmFxInstance *instance;
    const FmFxDescriptor *descriptor;
    const FmControlDescriptor *control;
    int32_t before;
    int32_t after;

    if (!shell || !shell->effect_count || parameter >= FM_FX_PARAMETER_COUNT)
        return 0;
    instance = &shell->effects[shell->selected];
    descriptor = instance->descriptor;
    if (parameter >= descriptor->parameter_count)
        return 0;
    control = &descriptor->parameters[parameter];
    before = instance->values[parameter];
    after = fm_control_clamp(control, before + delta);
    instance->values[parameter] = after;
    return before != after;
}

#endif
