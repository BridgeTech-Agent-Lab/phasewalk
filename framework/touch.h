/* SPDX-License-Identifier: MPL-2.0 */
#pragma once

#include <stdint.h>

#ifndef APP_TOUCH
#error "APP_TOUCH must be declared in app.h before including framework/touch.h"
#endif

#include <touch.h>

/* Product code uses this small contract instead of depending directly on the
 * upstream touch service names. The platform still owns the implementation. */
static inline void fm_touch_enable(void)
{
    touch_on(1);
}

static inline void fm_touch_poll(void)
{
    touch_poll();
}

static inline uint32_t fm_touch_keys(void)
{
    return touch_keys();
}
