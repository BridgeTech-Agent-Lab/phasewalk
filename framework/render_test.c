/* SPDX-License-Identifier: MPL-2.0 */
#include "render.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

typedef struct {
    uint32_t begins;
    uint32_t texts;
    uint32_t rects;
    uint32_t ends;
} RenderLog;

static void begin(void *context) { ++((RenderLog *)context)->begins; }
static void text(void *context, int32_t x, int32_t y, const char *value,
                 FmRenderStyle style)
{
    RenderLog *log = context;
    (void)x;
    (void)y;
    (void)value;
    (void)style;
    ++log->texts;
}
static void rect(void *context, int32_t x, int32_t y, int32_t width,
                 int32_t height, FmRenderStyle style)
{
    RenderLog *log = context;
    (void)x;
    (void)y;
    (void)width;
    (void)height;
    (void)style;
    ++log->rects;
}
static void end(void *context) { ++((RenderLog *)context)->ends; }

int main(void)
{
    RenderLog log = {0};
    FmStandardRenderOps ops = {begin, text, rect, end, &log};
    FmCreditsDescriptor credits = {
        "PRODUCT", "VERSION", "IDENTITY", "AUTHOR", "PLATFORM",
        "MPL-2.0", "FOOTER", 7u
    };
    FmCreditsRenderModel credits_model = {&credits, "AUTHORED", 0};
    FmMidiRenderModel midi = {
        FM_RENDER_MIDI_MANAGEMENT, "120", "OMNI", "INTERNAL", "1/8",
        "UP", "ALL", "--", "--", "IDLE", "--", 0u, "1", "3"
    };
    FmFxRenderModel fx = {0};
    FmStubRenderModel stub = {"EDIT", "1", "2"};

    fm_standard_render_credits(&ops, &credits_model);
    fm_standard_render_midi(&ops, &midi);
    fm_standard_render_fx(&ops, &fx);
    fm_standard_render_stub(&ops, &stub);
    CHECK(log.begins == 4u && log.ends == 4u);
    CHECK(log.texts > 20u && log.rects >= 2u);
    return 0;
}
