/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_OUTPUT_H
#define FM1_FRAMEWORK_OUTPUT_H

#include <stdint.h>

/* MAIN is a conservative product-owned trim. It is deliberately separate
 * from the platform MASTER value and is not a limiter or speaker router. */
enum {
    FM_MAIN_OUTPUT_DB_MIN = -24,
    FM_MAIN_OUTPUT_DB_DEFAULT = -24,
    FM_MAIN_OUTPUT_DB_MAX = 0
};

typedef struct {
    int8_t db;
    uint16_t gain_q12;
} FmMainOutput;

static inline uint16_t fm_main_output_gain_for_db(int32_t db)
{
    static const uint16_t gain_q12[] = {
        258u, 290u, 325u, 365u, 410u, 460u, 516u, 579u, 649u,
        728u, 817u, 917u, 1029u, 1154u, 1295u, 1453u, 1631u,
        1830u, 2053u, 2303u, 2584u, 2900u, 3254u, 3651u, 4096u
    };

    if (db < FM_MAIN_OUTPUT_DB_MIN)
        db = FM_MAIN_OUTPUT_DB_MIN;
    if (db > FM_MAIN_OUTPUT_DB_MAX)
        db = FM_MAIN_OUTPUT_DB_MAX;
    return gain_q12[db - FM_MAIN_OUTPUT_DB_MIN];
}

static inline void fm_main_output_init(FmMainOutput *output)
{
    if (!output)
        return;
    output->db = FM_MAIN_OUTPUT_DB_DEFAULT;
    output->gain_q12 = fm_main_output_gain_for_db(output->db);
}

static inline void fm_main_output_set_db(FmMainOutput *output, int32_t db)
{
    if (!output)
        return;
    if (db < FM_MAIN_OUTPUT_DB_MIN)
        db = FM_MAIN_OUTPUT_DB_MIN;
    if (db > FM_MAIN_OUTPUT_DB_MAX)
        db = FM_MAIN_OUTPUT_DB_MAX;
    output->db = (int8_t)db;
    output->gain_q12 = fm_main_output_gain_for_db(db);
}

static inline int32_t fm_main_output_apply(const FmMainOutput *output,
                                           int32_t sample)
{
    int64_t scaled;

    if (!output)
        return sample;
    scaled = (int64_t)sample * output->gain_q12;
    if (scaled >= 0)
        return (int32_t)((scaled + 2048) >> 12);
    return -(int32_t)(((-scaled) + 2048) >> 12);
}

#endif
