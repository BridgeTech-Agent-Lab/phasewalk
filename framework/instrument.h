#ifndef FM1_FRAMEWORK_INSTRUMENT_H
#define FM1_FRAMEWORK_INSTRUMENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    FM_CONTRACT_VERSION = 1,
    FM_MAX_FRAMES = 1024,
    FM_MAX_EVENTS = 128
};

typedef enum {
    FM_NOTE_ON = 1,
    FM_NOTE_OFF = 2,
    FM_PARAMETER = 3
} FmEventType;

typedef struct {
    size_t offset;      /* frame within this block */
    FmEventType type;
    uint16_t id;        /* MIDI note number or instrument parameter ID */
    float value;        /* on: velocity (0,1]; off: 0; parameter: declared units */
} FmEvent;

typedef struct {
    uint16_t id;
    const char *name;
    const char *unit;
    float minimum;
    float maximum;
    float initial;
} FmParameter;

typedef struct {
    void *state;
    const FmParameter *parameters;
    size_t parameter_count;
    void (*event)(void *state, const FmEvent *event);
    void (*render)(void *state, float *mono, size_t frames);
} FmInstrument;

/* Render 1..FM_MAX_FRAMES mono samples. Equal-offset events keep caller order
 * and are applied before the sample at that offset. Invalid input returns
 * false, leaving output and state untouched. Events and output must be disjoint.
 * The descriptor, metadata and callback implementations are trusted. */
bool fm_render_block(const FmInstrument *instrument, float *mono, size_t frames,
                     const FmEvent *events, size_t count);

#endif
