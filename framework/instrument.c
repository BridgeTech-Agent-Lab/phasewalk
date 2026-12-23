#include "framework/instrument.h"

static bool valid_event(const FmInstrument *instrument, const FmEvent *event)
{
    switch (event->type) {
    case FM_NOTE_ON:
        return event->id < 128 && event->value > 0.0f && event->value <= 1.0f;
    case FM_NOTE_OFF:
        return event->id < 128 && event->value == 0.0f;
    case FM_PARAMETER:
        for (size_t i = 0; i < instrument->parameter_count; ++i) {
            const FmParameter *p = &instrument->parameters[i];
            if (p->id == event->id)
                return event->value >= p->minimum && event->value <= p->maximum;
        }
        return false;
    default:
        return false;
    }
}

bool fm_render_block(const FmInstrument *instrument, float *mono, size_t frames,
                     const FmEvent *events, size_t count)
{
    if (!instrument || !instrument->state || !instrument->event ||
        !instrument->render || (instrument->parameter_count && !instrument->parameters) ||
        !mono || frames == 0 || frames > FM_MAX_FRAMES || count > FM_MAX_EVENTS ||
        (count && !events))
        return false;

    /* Validate the entire batch before the first callback or output write. */
    for (size_t i = 0; i < count; ++i) {
        if (events[i].offset >= frames ||
            (i > 0 && events[i].offset < events[i - 1].offset) ||
            !valid_event(instrument, &events[i]))
            return false;
    }

    size_t cursor = 0;
    for (size_t i = 0; i < count; ++i) {
        const FmEvent *event = &events[i];
        if (cursor < event->offset)
            instrument->render(instrument->state, mono + cursor, event->offset - cursor);
        instrument->event(instrument->state, event);
        cursor = event->offset;
    }
    instrument->render(instrument->state, mono + cursor, frames - cursor);
    return true;
}
