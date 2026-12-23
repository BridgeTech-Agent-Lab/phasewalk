/* SPDX-License-Identifier: MPL-2.0 */
#include "fx.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    static const FmControlDescriptor parameters[] = {
        {10u, "DRIVE", "percent", 0, 100, 25, FM_CONTROL_EDITABLE},
        {11u, "TONE", "percent", 0, 100, 50, FM_CONTROL_EDITABLE},
        {12u, "MIX", "percent", 0, 100, 75, FM_CONTROL_EDITABLE},
        {13u, "MODE", "detents", -2, 2, 0,
         FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED}
    };
    static const FmFxDescriptor descriptor = {
        3u, "TEST FX", 4u, parameters
    };
    FmFxShell shell;

    fm_fx_shell_init(&shell);
    CHECK(fm_fx_shell_register(&shell, &descriptor));
    CHECK(shell.effect_count == 1u);
    CHECK(!fm_fx_shell_is_active(&shell));
    CHECK(!fm_fx_shell_enabled(&shell));
    CHECK(fm_fx_shell_value(&shell, 0u) == 25);
    CHECK(fm_fx_shell_value(&shell, 3u) == 0);
    fm_fx_shell_select(&shell, 0u);
    CHECK(fm_fx_shell_selected(&shell) == &descriptor);
    fm_fx_shell_select(&shell, 1u);
    CHECK(fm_fx_shell_selected(&shell) == &descriptor);
    fm_fx_shell_enter(&shell);
    CHECK(fm_fx_shell_is_active(&shell));
    CHECK(fm_fx_shell_adjust(&shell, 0u, 10));
    CHECK(fm_fx_shell_value(&shell, 0u) == 35);
    CHECK(fm_fx_shell_adjust(&shell, 0u, -100));
    CHECK(fm_fx_shell_value(&shell, 0u) == 0);
    CHECK(fm_fx_shell_adjust(&shell, 3u, -2));
    CHECK(fm_fx_shell_value(&shell, 3u) == -2);
    CHECK(!fm_fx_shell_adjust(&shell, 3u, -1));
    fm_fx_shell_set_enabled(&shell, 1);
    CHECK(fm_fx_shell_enabled(&shell));
    fm_fx_shell_set_enabled(&shell, 0);
    CHECK(!fm_fx_shell_enabled(&shell));
    fm_fx_shell_exit(&shell);
    CHECK(!fm_fx_shell_is_active(&shell));
    return 0;
}
