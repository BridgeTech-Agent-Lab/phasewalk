/* SPDX-License-Identifier: MPL-2.0 */
/* Phasewalk begins as a silent Foundation-compliant stub. The public preset
 * screen and DEV calibration controls arrive before the binaural DSP. */
/* Phasewalk begins as a silent Foundation-compliant stub. The public preset
 * screen and DEV calibration controls arrive before the binaural DSP. */
#include "app.h"

#include "version.h"
#include "framework/instrument.c"
#include "framework/touch.h"

static int product_note = -1;

void app_init(void)
{
    product_note = -1;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    (void)master_q12;
    for (uint32_t index = 0; index < n; ++index) {
        lr[2u * index] = 0;
        lr[2u * index + 1u] = 0;
    }
}

void app_panic(void)
{
    app_init();
}

void app_ui_init(void)
{
    fm_touch_enable();
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

void app_frame(void)
{
    fm_touch_poll();
    (void)fm_touch_keys();
}

void app_input_only(void) {}
void app_say(const char *a, const char *b) { (void)a; (void)b; }

int app_expect(const char *what, int *got)
{
    if (!what || !got)
        return 0;
    if (what[0] == 'a' && what[1] == 'p' && what[2] == 'p'
        && what[3] == '_' && what[4] == 'n' && what[5] == 'a'
        && what[6] == 'm' && what[7] == 'e' && what[8] == 0) {
        *got = 10;
        return 1;
    }
    if (what[0] == 'n' && what[1] == 'o' && what[2] == 't'
        && what[3] == 'e' && what[4] == 0) {
        *got = product_note;
        return 1;
    }
    return 0;
}
