/* SPDX-License-Identifier: MPL-2.0 */
#ifndef PHASEWALK_BINAURAL_H
#define PHASEWALK_BINAURAL_H

#include <stdint.h>

uint32_t fm_binaural_phase_increment(uint32_t frequency_tenths);
int32_t fm_binaural_sine(uint32_t phase);

#endif
