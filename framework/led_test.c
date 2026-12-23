/* SPDX-License-Identifier: MPL-2.0 */
#include "led.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    FmLedFrame frame = {0};

    fm_led_compose(&frame, 0x0Fu, 0xFFu, 0x03u, 0x01u, 0x80u, 1);
    CHECK(frame.enabled == 1u);
    CHECK(frame.bright_buttons == 0x03u);
    CHECK(frame.dim_buttons == 0x0Cu);
    CHECK(frame.bright_keys == 0x81u);
    CHECK(frame.dim_keys == 0x7Eu);
    CHECK(frame.physical_keys == 0x01u);
    CHECK(frame.midi_keys == 0x80u);
    fm_led_range_indicate(&frame, -2, -4, 4, 0x01u, 0x02u);
    CHECK(frame.bright_buttons == 0x01u);
    CHECK(frame.mid_buttons == 0x02u);
    CHECK(frame.dim_buttons == 0x0Cu);

    fm_led_range_indicate(&frame, -4, -4, 4, 0x01u, 0x02u);
    CHECK(frame.bright_buttons == 0x01u);
    CHECK(frame.mid_buttons == 0u);
    CHECK(frame.dim_buttons == 0x0Cu);

    fm_led_compose(&frame, 0x0Fu, 0xFFu, 0x03u, 0x01u, 0x80u, 0);
    CHECK(frame.dim_buttons == 0u);
    CHECK(frame.dim_keys == 0u);
    return 0;
}
