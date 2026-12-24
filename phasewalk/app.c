/* SPDX-License-Identifier: MPL-2.0 */
/* Phasewalk's first audio slice is deliberately small: two fixed-point sine
 * oscillators with a shared carrier/beat model and no effects or LFOs. */
#include "app.h"

#include "build_id.h"
#include "identity.h"
#include "version.h"
#include "framework/binaural.h"
#include "framework/credits.h"
#include "framework/display.h"
#include "framework/encoder.h"
#include "framework/gesture.h"
#include "framework/binaural.c"
#include "framework/instrument.c"
#include "framework/led.h"
#include "framework/output.h"
#include "framework/page.h"
#include "framework/touch.h"
#include "ui/phasewalk_splash_assets.h"

enum {
    PHASEWALK_PAGE_DEV_1 = 1u,
    PHASEWALK_PAGE_DEV_2 = 5u,
    PHASEWALK_PAGE_FAMILY_DEV = 1u,
    PHASEWALK_PAGE_GLO = 2u,
    PHASEWALK_PAGE_FAMILY_GLO = 2u,
    PHASEWALK_PRESET_COUNT = 4u,
    PHASEWALK_PLAY_HOLD_FRAMES = 90u,
    PHASEWALK_CARRIER_MIN_TENTHS = 800,
    PHASEWALK_CARRIER_MAX_TENTHS = 10000,
    PHASEWALK_CARRIER_DEFAULT_TENTHS = 2200,
    PHASEWALK_BEAT_MIN_TENTHS = 0,
    PHASEWALK_BEAT_MAX_TENTHS = 400,
    PHASEWALK_BEAT_DEFAULT_TENTHS = 100,
    PHASEWALK_PHASE_MIN = 0,
    PHASEWALK_PHASE_MAX = 127,
    PHASEWALK_LEVEL_MIN_PERCENT = 0,
    PHASEWALK_LEVEL_MAX_PERCENT = 100,
    PHASEWALK_LEVEL_DEFAULT_PERCENT = 66
};

typedef struct {
    const char *name;
    int32_t carrier_tenths;
    int32_t beat_tenths;
    int32_t level_percent;
} PhasewalkPreset;

static const PhasewalkPreset phasewalk_presets[] = {
    {"RELAX", 2200, 60, 50},
    {"MEDITATE", 2200, 30, 50},
    {"ENERGIZE", 4000, 180, 66},
    {"DEEP JOURNEY", 1800, 80, 50},
};

static const FmPageDescriptor phasewalk_pages[] = {
    {PHASEWALK_PAGE_DEV_1, PHASEWALK_PAGE_FAMILY_DEV, B_SEL, B_HOME,
     FM_PAGE_SHORT, 0u},
    {PHASEWALK_PAGE_DEV_2, PHASEWALK_PAGE_FAMILY_DEV, B_SEL, B_HOME,
     FM_PAGE_SHORT, 0u},
    {PHASEWALK_PAGE_GLO, PHASEWALK_PAGE_FAMILY_GLO, B_GLO, B_HOME,
     FM_PAGE_SHORT, 0u}
};

static FmPageController phasewalk_pages_state;
static FmGestureRouter phasewalk_gestures;
static FmEncoderAcceleration phasewalk_encoder_acceleration[NE];
static FmDisplayState phasewalk_display;
static FmLedFrame phasewalk_leds;
static uint8_t phasewalk_preset;
static int32_t phasewalk_carrier_tenths;
static int32_t phasewalk_beat_tenths;
static int32_t phasewalk_phase;
static int32_t phasewalk_level_percent;
static uint32_t phasewalk_left_phase;
static uint32_t phasewalk_right_phase;
static uint32_t phasewalk_left_increment;
static uint32_t phasewalk_right_increment;
static int32_t phasewalk_level_q15;
static int32_t phasewalk_output_peak;
static uint8_t phasewalk_output_clip;
static FmMainOutput phasewalk_main_output;
static FmCreditsDescriptor phasewalk_credits = {
    "PHASEWALK", PRODUCT_VERSION_LABEL, PRODUCT_PACKAGE_ID,
    "HAZE ANDERSON", "FM1-BASE", "MPL-2.0",
    "INDEPENDENT PROJECT", B_HOME
};
static uint8_t phasewalk_credits_page;
static uint8_t phasewalk_running;
static uint8_t phasewalk_boot_sampled;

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

static int phasewalk_is_dev_page(uint8_t page)
{
    return page == PHASEWALK_PAGE_DEV_1 || page == PHASEWALK_PAGE_DEV_2;
}

static uint32_t phasewalk_dev_page_number(void)
{
    return phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV_2 ? 2u : 1u;
}

static int32_t phasewalk_display_hz(int32_t tenths)
{
    return (tenths + 5) / 10;
}

static int32_t phasewalk_center_text_x(const char *text)
{
    uint32_t length = 0u;

    while (text && text[length])
        ++length;
    return 120 - (int32_t)(length * 3u);
}

static void phasewalk_tenths_text(int32_t tenths, char *text)
{
    uint32_t length;

    phasewalk_int_text(tenths / 10, text);
    for (length = 0u; text[length]; ++length)
        ;
    text[length++] = '.';
    text[length++] = (char)('0' + tenths % 10);
    text[length] = 0;
}

static void phasewalk_draw_splash_row(const uint8_t *row, uint32_t y)
{
    uint32_t x = 0u;

    while (x < phasewalk_splash_width) {
        uint32_t color_index =
            (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
        uint32_t start = x++;
        while (x < phasewalk_splash_width
               && (((row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu)
                   == color_index))
            ++x;
        cv_rect((int32_t)start, (int32_t)y, (int32_t)(x - start), 1,
                phasewalk_splash_colors[color_index]);
    }
}

static void phasewalk_draw_splash_raster(void)
{
    static uint8_t window[4096];
    static uint8_t row[120];
    uint32_t input = 0u;
    uint32_t output = 0u;
    uint32_t window_position = 0u;
    uint32_t row_bytes = 0u;
    uint8_t control = 0u;
    uint8_t control_bits = 0u;

    cv_begin(phasewalk_splash_width, phasewalk_splash_height,
             phasewalk_splash_colors[0]);
    while (output < phasewalk_splash_width * phasewalk_splash_height
           && input < phasewalk_splash_data_size) {
        if (!control_bits) {
            control = phasewalk_splash_data[input++];
            control_bits = 8u;
        }
        if (control & 1u) {
            uint8_t value = phasewalk_splash_data[input++];
            window[window_position] = value;
            row[row_bytes++] = value;
            window_position = (window_position + 1u) & 4095u;
            ++output;
            if (row_bytes == 120u) {
                phasewalk_draw_splash_row(row, (output / 120u) - 1u);
                row_bytes = 0u;
            }
        } else {
            uint32_t offset = ((uint32_t)phasewalk_splash_data[input] << 4)
                | ((uint32_t)phasewalk_splash_data[input + 1u] >> 4);
            uint32_t length =
                (phasewalk_splash_data[input + 1u] & 0x0Fu) + 3u;
            input += 2u;
            for (uint32_t i = 0u;
                 i < length
                 && output < phasewalk_splash_width * phasewalk_splash_height;
                 ++i) {
                uint8_t value = window[(window_position - offset) & 4095u];
                window[window_position] = value;
                row[row_bytes++] = value;
                window_position = (window_position + 1u) & 4095u;
                ++output;
                if (row_bytes == 120u) {
                    phasewalk_draw_splash_row(row, (output / 120u) - 1u);
                    row_bytes = 0u;
                }
            }
        }
        control >>= 1;
        --control_bits;
    }
    cv_blit(0, 0);
}

static void phasewalk_refresh_audio_parameters(void)
{
    int32_t half_beat = phasewalk_beat_tenths / 2;
    uint32_t left_tenths = (uint32_t)(phasewalk_carrier_tenths - half_beat);
    uint32_t right_tenths = (uint32_t)(phasewalk_carrier_tenths + half_beat);

    phasewalk_left_increment = fm_binaural_phase_increment(left_tenths);
    phasewalk_right_increment = fm_binaural_phase_increment(right_tenths);
    phasewalk_level_q15 =
        (phasewalk_level_percent * 32767 + 50) / 100;
}

static void phasewalk_apply_preset(void)
{
    const PhasewalkPreset *preset = &phasewalk_presets[phasewalk_preset];

    phasewalk_carrier_tenths = preset->carrier_tenths;
    phasewalk_beat_tenths = preset->beat_tenths;
    phasewalk_level_percent = preset->level_percent;
    phasewalk_refresh_audio_parameters();
}

static void phasewalk_draw_splash(void)
{
    phasewalk_draw_splash_raster();
}

static void phasewalk_draw_dev(void)
{
    char value[16];

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(18, 24, &FONT_B, "PHASEWALK DEV", C_HI);
    cv_text(188, 24, &FONT_XS,
            phasewalk_dev_page_number() == 1u ? "1/2" : "2/2", C_GRAY);
    if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV_1) {
        cv_text(18, 52, &FONT_XS, "CARRIER", C_GRAY);
        phasewalk_int_text(phasewalk_display_hz(phasewalk_carrier_tenths), value);
        cv_text(18, 70, &FONT_B, value, C_HI);
        cv_text(62, 70, &FONT_XS, "HZ", C_WHITE);
        cv_text(118, 52, &FONT_XS, "BEAT", C_GRAY);
        phasewalk_tenths_text(phasewalk_beat_tenths, value);
        cv_text(118, 70, &FONT_B, value, C_HI);
        cv_text(160, 70, &FONT_XS, "HZ", C_WHITE);
        cv_text(18, 116, &FONT_XS, "K1 CARRIER", C_GRAY);
        cv_text(118, 116, &FONT_XS, "K2 BEAT", C_GRAY);
    } else {
        char main_db[16];

        phasewalk_int_text(phasewalk_main_output.db, main_db);
        cv_text(18, 52, &FONT_XS, "PHASE", C_GRAY);
        phasewalk_int_text(phasewalk_phase, value);
        cv_text(18, 70, &FONT_B, value, C_HI);
        cv_text(118, 52, &FONT_XS, "LEVEL", C_GRAY);
        phasewalk_int_text(phasewalk_level_percent, value);
        cv_text(118, 70, &FONT_B, value, C_HI);
        cv_text(154, 70, &FONT_XS, "%", C_WHITE);
        cv_text(18, 116, &FONT_XS, "K1 PHASE", C_GRAY);
        cv_text(118, 116, &FONT_XS, "K2 LEVEL", C_GRAY);
        cv_text(118, 146, &FONT_XS, "K3 MAIN dB", C_GRAY);
        cv_text(118, 164, &FONT_B, main_db, C_HI);
        cv_text(154, 164, &FONT_XS, "dB", C_WHITE);
    }
    cv_text(18, 184, &FONT_XS, "DEV ID", C_GRAY);
    cv_text(58, 184, &FONT_XS, PRODUCT_BUILD_ID, C_WHITE);
    cv_text(18, 204, &FONT_XS, "SEL NEXT DEV PAGE", C_GRAY);
    cv_text(18, 222, &FONT_XS, "HOME EXIT", C_WHITE);
    cv_blit(0, 0);
}

static void phasewalk_draw_glo(void)
{
    char main_db[16], master[16];

    phasewalk_int_text(phasewalk_main_output.db, main_db);
    phasewalk_int_text((int32_t)(plat_master() * 100u / 4096u), master);
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(18, 24, &FONT_B, "MAIN OUTPUT", C_HI);
    cv_text(188, 24, &FONT_XS, "1/1", C_GRAY);
    cv_text(18, 62, &FONT_XS, "MAIN dB", C_GRAY);
    cv_text(18, 80, &FONT_B, main_db, C_HI);
    cv_text(58, 80, &FONT_XS, "dB", C_WHITE);
    cv_text(118, 62, &FONT_XS, "MASTER", C_GRAY);
    cv_text(118, 80, &FONT_B, master, C_HI);
    cv_text(18, 122, &FONT_XS, "RANGE", C_GRAY);
    cv_text(18, 140, &FONT_B, "-24..0", C_HI);
    cv_text(118, 122, &FONT_XS, "SAFE START", C_GRAY);
    cv_text(118, 140, &FONT_B, "-24 dB", C_HI);
    cv_text(18, 184, &FONT_XS, "K1 MAIN OUTPUT TRIM", C_GRAY);
    cv_text(18, 208, &FONT_XS, "LOWER BEFORE PLAYING", C_GRAY);
    cv_text(18, 226, &FONT_XS, "HOME EXIT", C_WHITE);
    cv_blit(0, 0);
}

static void phasewalk_draw_credits(void)
{
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(16, 17, &FONT_B, "PHASEWALK", C_HI);
    cv_text(168, 19, &FONT_T, PRODUCT_VERSION_LABEL, C_WHITE);
    cv_text(16, 39, &FONT_XS, phasewalk_credits.package_identity, C_GRAY);
    cv_text(16, 49, &FONT_XS, "MADE BY", C_GRAY);
    cv_text(16, 62, &FONT_B, "HAZE ANDERSON", C_WHITE);
    cv_text(16, 89, &FONT_XS, "DEVELOPMENT ASSISTANCE", C_GRAY);
    cv_text(16, 102, &FONT_B, "OPENAI CODEX", C_WHITE);
    cv_text(16, 129, &FONT_XS, "PLATFORM", C_GRAY);
    cv_text(16, 142, &FONT_XS, "FM1-BASE / CHARLES VESTAL", C_WHITE);
    cv_text(16, 169, &FONT_XS, "LICENSE", C_GRAY);
    cv_text(16, 182, &FONT_B, "MPL-2.0 / FELUCCA-BSP", C_WHITE);
    cv_text(16, 204, &FONT_T, "INDEPENDENT PROJECT", C_GRAY);
    cv_text(16, 216, &FONT_T, "NO MANUFACTURER AFFILIATION", C_GRAY);
    cv_text(156, 216, &FONT_T, PRODUCT_PACKAGE_ID, C_GRAY);
    cv_blit(0, 0);
}

static void phasewalk_draw_xy(void)
{
    uint32_t left_phase = phasewalk_left_phase;
    uint32_t right_phase = phasewalk_right_phase;
    int32_t left_previous = fm_binaural_sine(left_phase);
    int32_t right_previous = fm_binaural_sine(right_phase);
    int32_t previous_x = 120 + (left_previous * 96) / 32768;
    int32_t previous_y = 132 - (right_previous * 96) / 32768;

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_text(84, 20, &FONT_B, "PHASEWALK", C_HI);
    cv_rect(24, 50, 192, 164, C_DIM);
    cv_line(24, 132, 215, 132, C_DIM);
    cv_line(120, 50, 120, 213, C_DIM);
    for (uint32_t index = 0u; index < 240u; ++index) {
        uint32_t next_left_phase = left_phase + phasewalk_left_increment;
        uint32_t next_right_phase = right_phase + phasewalk_right_increment;
        int32_t left_sample = fm_binaural_sine(next_left_phase);
        int32_t right_sample = fm_binaural_sine(next_right_phase);
        int32_t next_x = 120 + (left_sample * 96) / 32768;
        int32_t next_y = 132 - (right_sample * 96) / 32768;

        cv_line(previous_x, previous_y, next_x, next_y, C_HI);
        previous_x = next_x;
        previous_y = next_y;
        left_phase = next_left_phase;
        right_phase = next_right_phase;
    }
    cv_text(phasewalk_center_text_x(phasewalk_presets[phasewalk_preset].name),
            226, &FONT_XS, phasewalk_presets[phasewalk_preset].name,
            C_WHITE);
    cv_blit(0, 0);
}

static void phasewalk_draw(void)
{
    uint32_t signature = 2166136261u;

    signature = fm_display_signature_mix(signature,
                                         phasewalk_pages_state.active_id);
    signature = fm_display_signature_mix(signature, phasewalk_preset);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_carrier_tenths);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_beat_tenths);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_phase);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)phasewalk_level_percent);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)(phasewalk_main_output.db -
                                                    FM_MAIN_OUTPUT_DB_MIN));
    signature = fm_display_signature_mix(signature,
                                         phasewalk_main_output.gain_q12);
    signature = fm_display_signature_mix(signature, phasewalk_left_phase);
    signature = fm_display_signature_mix(signature, phasewalk_right_phase);
    signature = fm_display_signature_mix(signature, phasewalk_running);
    signature = fm_display_signature_mix(signature, phasewalk_credits_page);
    if (!fm_display_should_redraw(&phasewalk_display, signature))
        return;
    if (phasewalk_credits_page)
        phasewalk_draw_credits();
    else if (phasewalk_is_dev_page(phasewalk_pages_state.active_id))
        phasewalk_draw_dev();
    else if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_GLO)
        phasewalk_draw_glo();
    else
        phasewalk_draw_xy();
}

static void phasewalk_update_lights(void)
{
    uint32_t all_buttons = (1u << NB) - 1u;
    uint32_t all_keys = (1u << NKEYS) - 1u;
    uint32_t bright_buttons = fm_page_controller_led_buttons(
        &phasewalk_pages_state, phasewalk_pages,
        sizeof phasewalk_pages / sizeof phasewalk_pages[0], 0u);

    if (phasewalk_credits_page) {
        bright_buttons |= (1u << B_EDIT) | (1u << B_HOME);
    } else if (phasewalk_is_dev_page(phasewalk_pages_state.active_id)) {
        bright_buttons |= 1u << B_EDIT;
    } else if (phasewalk_pages_state.active_id == FM_PAGE_NONE) {
        bright_buttons |= 1u << B_GLO;
    }

    fm_led_compose(&phasewalk_leds, all_buttons, all_keys, bright_buttons,
                   0u, 0u, 1);
    plat_play_red(phasewalk_running);
    if (phasewalk_running)
        phasewalk_leds.bright_buttons |= 1u << B_PLAY;
    else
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
    if (events.short_press & (1u << B_PLAY)) {
        phasewalk_running = (uint8_t)!phasewalk_running;
        if (!phasewalk_running) {
            phasewalk_left_phase = 0u;
            phasewalk_right_phase = 0u;
        }
        return;
    }
    if (phasewalk_credits_page) {
        if (events.short_press & (1u << B_HOME))
            phasewalk_credits_page = 0u;
        return;
    }
    if (phasewalk_pages_state.active_id != FM_PAGE_NONE) {
        if (phasewalk_is_dev_page(phasewalk_pages_state.active_id)
            && (events.short_press & (1u << B_SEL))) {
            fm_page_controller_select(&phasewalk_pages_state, phasewalk_pages,
                                      page_count, B_SEL);
            return;
        }
        (void)fm_page_controller_exit_if_pressed(
            &phasewalk_pages_state, phasewalk_pages, page_count,
            events.short_press);
        return;
    }
    if (events.long_press & (1u << B_EDIT)) {
        phasewalk_credits_page = 1u;
    } else if (events.short_press & (1u << B_GLO))
        fm_page_controller_select(&phasewalk_pages_state, phasewalk_pages,
                                  page_count, B_GLO);
}

static void phasewalk_handle_encoders(void)
{
    for (uint32_t role = 0u; role < NE; ++role) {
        int32_t delta = fm_encoder_accelerated_delta(
            &phasewalk_encoder_acceleration[role], plat_enc((int)role));

        if (!delta)
            continue;
        if (phasewalk_is_dev_page(phasewalk_pages_state.active_id)) {
            if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_DEV_1) {
                if (role == EN_K1)
                    phasewalk_carrier_tenths = phasewalk_clamp(
                        phasewalk_carrier_tenths + delta * 10,
                        PHASEWALK_CARRIER_MIN_TENTHS,
                        PHASEWALK_CARRIER_MAX_TENTHS);
                else if (role == EN_K2)
                    phasewalk_beat_tenths = phasewalk_clamp(
                        phasewalk_beat_tenths + delta * 10,
                        PHASEWALK_BEAT_MIN_TENTHS,
                        PHASEWALK_BEAT_MAX_TENTHS);
            } else if (role == EN_K1) {
                phasewalk_phase = phasewalk_clamp(
                    phasewalk_phase + delta, PHASEWALK_PHASE_MIN,
                    PHASEWALK_PHASE_MAX);
            } else if (role == EN_K2) {
                phasewalk_level_percent = phasewalk_clamp(
                    phasewalk_level_percent + delta,
                    PHASEWALK_LEVEL_MIN_PERCENT,
                    PHASEWALK_LEVEL_MAX_PERCENT);
            } else if (role == EN_K3) {
                int32_t next = (int32_t)phasewalk_main_output.db + delta;
                fm_main_output_set_db(&phasewalk_main_output, next);
            }
            phasewalk_refresh_audio_parameters();
        } else if (phasewalk_pages_state.active_id == PHASEWALK_PAGE_GLO) {
            if (role == EN_K1) {
                int32_t next = (int32_t)phasewalk_main_output.db + delta;
                fm_main_output_set_db(&phasewalk_main_output, next);
            }
        } else if (phasewalk_pages_state.active_id == FM_PAGE_NONE) {
            if (role == EN_K1) {
                phasewalk_carrier_tenths = phasewalk_clamp(
                    phasewalk_carrier_tenths + delta * 10,
                    PHASEWALK_CARRIER_MIN_TENTHS,
                    PHASEWALK_CARRIER_MAX_TENTHS);
                phasewalk_refresh_audio_parameters();
            } else if (role == EN_K2) {
                phasewalk_beat_tenths = phasewalk_clamp(
                    phasewalk_beat_tenths + delta * 10,
                    PHASEWALK_BEAT_MIN_TENTHS,
                    PHASEWALK_BEAT_MAX_TENTHS);
                phasewalk_refresh_audio_parameters();
            } else if (role == EN_K3) {
                phasewalk_phase = phasewalk_clamp(
                    phasewalk_phase + delta, PHASEWALK_PHASE_MIN,
                    PHASEWALK_PHASE_MAX);
                phasewalk_refresh_audio_parameters();
            } else if (role == EN_K4) {
                phasewalk_level_percent = phasewalk_clamp(
                    phasewalk_level_percent + delta,
                    PHASEWALK_LEVEL_MIN_PERCENT,
                    PHASEWALK_LEVEL_MAX_PERCENT);
                phasewalk_refresh_audio_parameters();
            } else if (role == EN_PRESET) {
                int32_t next = (int32_t)phasewalk_preset + delta;
                while (next < 0)
                    next += PHASEWALK_PRESET_COUNT;
                while (next >= PHASEWALK_PRESET_COUNT)
                    next -= PHASEWALK_PRESET_COUNT;
                phasewalk_preset = (uint8_t)next;
                phasewalk_apply_preset();
            }
        }
    }
}

void app_init(void)
{
    fm_page_controller_init(&phasewalk_pages_state);
    phasewalk_preset = 0u;
    phasewalk_carrier_tenths = PHASEWALK_CARRIER_DEFAULT_TENTHS;
    phasewalk_beat_tenths = PHASEWALK_BEAT_DEFAULT_TENTHS;
    phasewalk_phase = 0;
    phasewalk_level_percent = PHASEWALK_LEVEL_DEFAULT_PERCENT;
    phasewalk_left_phase = 0u;
    phasewalk_right_phase = 0u;
    phasewalk_output_peak = 0;
    phasewalk_output_clip = 0u;
    phasewalk_credits_page = 0u;
    phasewalk_running = 0u;
    phasewalk_boot_sampled = 0u;
    fm_main_output_init(&phasewalk_main_output);
    fm_main_output_set_db(&phasewalk_main_output, 0);
    phasewalk_apply_preset();
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t master = master_q12 > 4096u ? 4096u : master_q12;

    for (uint32_t index = 0; index < n; ++index) {
        if (!phasewalk_running) {
            lr[2u * index] = 0;
            lr[2u * index + 1u] = 0;
            continue;
        }
        int32_t left = fm_binaural_sine(phasewalk_left_phase);
        int32_t right = fm_binaural_sine(phasewalk_right_phase);
        int32_t left_abs;
        int32_t right_abs;

        left = (left * phasewalk_level_q15) >> 15;
        right = (right * phasewalk_level_q15) >> 15;
        left = fm_main_output_apply(&phasewalk_main_output, left);
        right = fm_main_output_apply(&phasewalk_main_output, right);
        left = (left * (int32_t)master + 2048) >> 12;
        right = (right * (int32_t)master + 2048) >> 12;
        if (left > 32767 || left < -32768 || right > 32767
            || right < -32768)
            phasewalk_output_clip = 1u;
        left_abs = left < 0 ? -left : left;
        right_abs = right < 0 ? -right : right;
        if (left_abs > phasewalk_output_peak)
            phasewalk_output_peak = left_abs;
        if (right_abs > phasewalk_output_peak)
            phasewalk_output_peak = right_abs;
        lr[2u * index] = left;
        lr[2u * index + 1u] = right;
        phasewalk_left_phase += phasewalk_left_increment;
        phasewalk_right_phase += phasewalk_right_increment;
    }
}

void app_panic(void)
{
    phasewalk_running = 0u;
    phasewalk_left_phase = 0u;
    phasewalk_right_phase = 0u;
}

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
    phasewalk_draw_splash();
    fm1_delay_ms(3200u);
#endif
}

void app_frame(void)
{
    if (!phasewalk_boot_sampled) {
        phasewalk_boot_sampled = 1u;
        if (plat_buttons() & (1u << B_EDIT))
            phasewalk_pages_state.active_id = PHASEWALK_PAGE_DEV_1;
    }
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
        *got = phasewalk_is_dev_page(phasewalk_pages_state.active_id);
    else if (same_text(what, "preset"))
        *got = phasewalk_preset;
    else if (same_text(what, "carrier_hz"))
        *got = phasewalk_display_hz(phasewalk_carrier_tenths);
    else if (same_text(what, "beat_hz"))
        *got = phasewalk_display_hz(phasewalk_beat_tenths);
    else if (same_text(what, "left_hz_tenths"))
        *got = phasewalk_carrier_tenths - phasewalk_beat_tenths / 2;
    else if (same_text(what, "right_hz_tenths"))
        *got = phasewalk_carrier_tenths + phasewalk_beat_tenths / 2;
    else if (same_text(what, "beat_hz_tenths"))
        *got = phasewalk_beat_tenths;
    else if (same_text(what, "phase"))
        *got = phasewalk_phase;
    else if (same_text(what, "level_percent"))
        *got = phasewalk_level_percent;
    else if (same_text(what, "output_peak"))
        *got = phasewalk_output_peak;
    else if (same_text(what, "output_clip"))
        *got = phasewalk_output_clip;
    else if (same_text(what, "running"))
        *got = phasewalk_running;
    else if (same_text(what, "credits_page"))
        *got = phasewalk_credits_page;
    else if (same_text(what, "dev_page"))
        *got = phasewalk_is_dev_page(phasewalk_pages_state.active_id)
            ? (int)phasewalk_dev_page_number() : 0;
    else if (same_text(what, "play_led_green"))
        *got = !phasewalk_running;
    else if (same_text(what, "play_led_red"))
        *got = phasewalk_running;
    else if (same_text(what, "main_db"))
        *got = phasewalk_main_output.db;
    else if (same_text(what, "main_gain_q12"))
        *got = phasewalk_main_output.gain_q12;
    else if (same_text(what, "xy_page"))
        *got = phasewalk_pages_state.active_id == FM_PAGE_NONE;
    else if (same_text(what, "led_buttons"))
        *got = (int)phasewalk_leds.bright_buttons;
    else
        return 0;
    return 1;
}
