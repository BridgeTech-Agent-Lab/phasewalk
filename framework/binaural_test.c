/* SPDX-License-Identifier: MPL-2.0 */
#include "binaural.h"
#include "binaural.c"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

static int32_t absolute_value(int32_t value)
{
    return value < 0 ? -value : value;
}

int main(void)
{
    uint32_t increment;

    increment = fm_binaural_phase_increment(2200u);
    CHECK(increment > 21426000u && increment < 21426300u);
    CHECK(absolute_value(fm_binaural_sine(0u)) < 2);
    CHECK(fm_binaural_sine(0x40000000u) > 32700);
    CHECK(absolute_value(fm_binaural_sine(0x80000000u)) < 2);
    CHECK(fm_binaural_sine(0xC0000000u) < -32700);
    return 0;
}
