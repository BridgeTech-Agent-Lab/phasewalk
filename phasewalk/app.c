/* SPDX-License-Identifier: MPL-2.0 */
/* Phasewalk's first product slice is deliberately UI-only. It establishes the
 * public preset and DEV calibration contracts before binaural DSP is added. */
#include "app.h"

#include "version.h"
#include "framework/display.h"
#include "framework/encoder.h"
#include "framework/gesture.h"
#include "framework/instrument.c"
#include "framework/led.h"
#include "framework/page.h"
#include "framework/touch.h"

enum {
    PHASEWALK_PAGE_DEV = 1u,
    PHASEWALK_PAGE_FAMILY_DEV = 1u,
    PHASEWALK_PRESET_COUNT = 4u,
    PHASEWALK_PLAY_HOLD_FRAMES = 90u,
    PHASEWALK_CARRIER_MIN = 40,
    PHASEWALK_CARRIER_MAX = 1000,
    PHASEWALK_BEAT_MIN = 1,
    PHASEWALK_BEAT_MAX = 40,
    PHASEWALK_PHASE_MIN = 0,
    PHASEWALK_PHASE_MAX = 127,
    PHASEWALK_LEVEL_MIN = -48,
    PHASEWALK_LEVEL_MAX = 0
};

static const FmPageDescriptor phasewalk_pages[] = {
    {PHASEWALK_PAGE_DEV, PHASEWALK_PAGE_FAMILY_DEV, B_EDIT, B_HOME,
     FM_PAGE_SHORT, 0u}
};

static const char *const phasewalk_presets[PHASEWALK_PRESET_COUNT] = {
    "RELAX", "ENERGIZE", "MEDITATE", "DEEP JOURNEY"
};

static FmPageController phasewalk_pages_state;
static FmGestureRouter phasewalk_gestures;
static FmEncoderAcceleration phasewalk_encoder_acceleration[NE];
static FmDisplayState phasewalk_display;
static FmLedFrame phasewalk_leds;
static uint8_t phasewalk_preset;
static int32_t phasewalk_carrier_hz;
static int32_t phasewalk_beat_hz;
static int32_t phasewalk_phase;
static int32_t phasewalk_level_db;

static int same_text(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

static void phasewalk_int_text(int32_t value, char *text)
{
    char reversed[12];
    uint32_t length = 0u;
    uint32_t start = 0u;
    uint32_t magnitude;

    if (!text)
        return;
    if (value < 0) {
        text[0] = '-';
        start = 1u;
        magnitude = (uint32_t)(-(value + 1)) + 1u;
    } else {
        magnitude = (uint32_t)value;
    }
    do {
        reversed[length++] = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude && length < sizeof reversed);
    while (length)
        text[start++] = reversed[--length];
    text[start] = 0;
}

static int32_t phasewalk_clamp(int32_t value, int32_t minimum,
                               int32_t maximum)
{
    return value < minimum ? minimum : value > maximum ? maximum : value;
}

static void phasewalk_draw_public(void)
{
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(18, 24, &FONT_B, "PHASEWALK", C_HI);
    cv_text(18, 54, &FONT_XS, "BINAURAL TONE INSTRUMENT", C_GRAY);
    cv_text(18, 92, &FONT_XS, "PRESET", C_GRAY);
    cv_text(18, 112, &FONT_B, phasewalk_presets[phasewalk_preset], C_HI);
    cv_text(18, 152, &FONT_XS, "HEADPHONES / USB STEREO", C_WHITE);
    cv_text(18, 176, &FONT_XS, "EDIT: DEV CALIBRATION", C_GRAY);
    cv_text(18, 208, &FONT_XS, "AUDIO ENGINE: SILENT STUB", C_DIM);
    cv_blit(0, 0);
}

static void phasewalk_draw_dev(void)
{
    char value[16];

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(18, 24, &FONT_B, "PHASEWALK DEV", C_HI);
    cv_text(18, 48, &FONT_XS, "CALIBRATION STUB", C_GRAY);
    cv_text(18, 82, &FONT_XS, "CARRIER", C_GRAY);
    phasewalk_int_text(phasewalk_carrier_hz, value);
    cv_text(18, 100, &FONT_B, value, C_HI);
    cv_text(62, 100, &FONT_XS, "HZ", C_WHITE);
    cv_text(118, 82, &FONT_XS, "BEAT", C_GRAY);
    phasewalk_int_text(phasewalk_beat_hz, value);
    cv_text(118, 100, &FONT_B, value, C_HI);
    cv_text(148, 100, &FONT_XS, "HZ", C_WHITE);
    cv_text(18, 136, &FONT_XS, "PHASE", C_GRAY);
    phasewalk_int_text(phasewalk_phase, value);
    cv_text(18, 154, &FONT_B, value, C_HI);
    cv_text(118, 136, &FONT_XS, "LEVEL", C_GRAY);
    phasewalk_int_text(phasewalk_level_db, value);
    cv_text(118, 154, &FONT_B, value, C_HI);
    cv_text(154, 154, &FONT_XS, "DB", C_WHITE);
    cv_text(18, 186, &FONT_XS, "K1 CARRIER  K2 BEAT", C_GRAY);
    cv_text(18, 204, &FONT_XS, "K3 PHASE    K4 LEVEL", C_GRAY);
    cv_text(18, 222, &FONT_XS, "HOME EXIT", C_WHITE);
    cv_blit(0, 0);
}

static void phasewalk_draw(void)
{
    uint32_t signature = 2166136261u;

    signature = fm_display_signature_mix(signature,
                                         phasewalk_pages_state.active_id);
    signature = fm_display_signature_mix(signature, phasewalk_preset);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_carrier_hz);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_beat_hz);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_phase);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_level_db);
    if (!fm_display_should_redraw(&phasewalk_display, signature))
        return;
    if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV)
        phasewalk_draw_dev();
    else
        phasewalk_draw_public();
}

static void phasewalk_update_lights(void)
{
    uint32_t all_buttons = (1u << NB) - 1u;
    uint32_t all_keys = (1u << NKEYS) - 1u;
    uint32_t bright_buttons = fm_page_controller_led_buttons(
        &phasewalk_pages_state, phasewalk_pages,
        sizeof phasewalk_pages / sizeof phasewalk_pages[0], 0u);

    fm_led_compose(&phasewalk_leds, all_buttons, all_keys, bright_buttons,
                   0u, 0u, 1);
    phasewalk_leds.bright_buttons |= LED_PLAY_GREEN;
    plat_lights(phasewalk_leds.bright_buttons, phasewalk_leds.bright_keys,
                phasewalk_leds.dim_buttons, phasewalk_leds.dim_keys,
                phasewalk_leds.enabled);
    plat_lights_mid(phasewalk_leds.mid_buttons, phasewalk_leds.mid_keys);
}

static void phasewalk_handle_buttons(void)
{
    FmGestureEvents events = fm_gesture_update(
        &phasewalk_gestures, plat_buttons(), PHASEWALK_PLAY_HOLD_FRAMES);
    uint32_t page_count = sizeof phasewalk_pages / sizeof phasewalk_pages[0];

    if (events.long_press & (1u << B_PLAY))
        app_panic();
    if (phasewalk_pages_state.active_id != FM_PAGE_NONE) {
        (void)fm_page_controller_exit_if_pressed(
            &phasewalk_pages_state, phasewalk_pages, page_count,
            events.short_press);
        return;
    }
    if ((events.short_press | events.long_press) & (1u << B_EDIT))
        fm_page_controller_select(&phasewalk_pages_state, phasewalk_pages,
                                  page_count, B_EDIT);
}

static void phasewalk_handle_encoders(void)
{
    for (uint32_t role = 0u; role < NE; ++role) {
        int32_t delta = fm_encoder_accelerated_delta(
            &phasewalk_encoder_acceleration[role], plat_enc((int)role));

        if (!delta)
            continue;
        if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV) {
            if (role == EN_K1)
                phasewalk_carrier_hz = phasewalk_clamp(
                    phasewalk_carrier_hz + delta, PHASEWALK_CARRIER_MIN,
                    PHASEWALK_CARRIER_MAX);
            else if (role == EN_K2)
                phasewalk_beat_hz = phasewalk_clamp(
                    phasewalk_beat_hz + delta, PHASEWALK_BEAT_MIN,
                    PHASEWALK_BEAT_MAX);
            else if (role == EN_K3)
                phasewalk_phase = phasewalk_clamp(
                    phasewalk_phase + delta, PHASEWALK_PHASE_MIN,
                    PHASEWALK_PHASE_MAX);
            else if (role == EN_K4)
                phasewalk_level_db = phasewalk_clamp(
                    phasewalk_level_db + delta, PHASEWALK_LEVEL_MIN,
                    PHASEWALK_LEVEL_MAX);
        } else if (role == EN_PRESET) {
            int32_t next = (int32_t)phasewalk_preset + delta;
            while (next < 0)
                next += PHASEWALK_PRESET_COUNT;
            while (next >= PHASEWALK_PRESET_COUNT)
                next -= PHASEWALK_PRESET_COUNT;
            phasewalk_preset = (uint8_t)next;
        }
    }
}

void app_init(void)
{
    fm_page_controller_init(&phasewalk_pages_state);
    phasewalk_preset = 0u;
    phasewalk_carrier_hz = 440;
    phasewalk_beat_hz = 6;
    phasewalk_phase = 0;
    phasewalk_level_db = -24;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    (void)master_q12;
    for (uint32_t index = 0; index < n; ++index) {
        lr[2u * index] = 0;
        lr[2u * index + 1u] = 0;
    }
}

void app_panic(void) {}

void app_ui_init(void)
{
    fm_touch_enable();
    lcd_fill(0, 0, FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
}

void app_redraw(void)
{
    fm_display_invalidate(&phasewalk_display);
}

void app_splash(void)
{
#ifndef PLAT_HOST
    if (plat_buttons() & (1u << B_EDIT)) {
        fm1_delay_ms(1600u);
        if (plat_buttons() & (1u << B_EDIT))
            fm_page_controller_select(
                &phasewalk_pages_state, phasewalk_pages,
                sizeof phasewalk_pages / sizeof phasewalk_pages[0], B_EDIT);
    }
    fm1_delay_ms(3000u);
#endif
}

void app_frame(void)
{
    fm_touch_poll();
    (void)fm_touch_keys();
    phasewalk_handle_buttons();
    phasewalk_handle_encoders();
    phasewalk_update_lights();
    phasewalk_draw();
}

void app_input_only(void)
{
    /* Foundation routes product gestures once from app_frame(). Processing
     * them again during the between-frame callback can consume HOME releases
     * before the UI frame observes them. */
}

void app_say(const char *a, const char *b)
{
    (void)a;
    (void)b;
}

int app_expect(const char *what, int *got)
{
    if (!what || !got)
        return 0;
    if (same_text(what, "app_name"))
        *got = 10;
    else if (same_text(what, "note"))
        *got = -1;
    else if (same_text(what, "page"))
        *got = phasewalk_pages_state.active_id;
    else if (same_text(what, "dev_ui"))
        *got = phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV;
    else if (same_text(what, "preset"))
        *got = phasewalk_preset;
    else if (same_text(what, "carrier_hz"))
        *got = phasewalk_carrier_hz;
    else if (same_text(what, "beat_hz"))
        *got = phasewalk_beat_hz;
    else if (same_text(what, "phase"))
        *got = phasewalk_phase;
    else if (same_text(what, "level_db"))
        *got = phasewalk_level_db;
    else if (same_text(what, "led_buttons"))
        *got = (int)phasewalk_leds.bright_buttons;
    else
        return 0;
    return 1;
}
