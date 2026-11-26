/*
 * pad_homes.h -- where the native model keeps the per-pad words of the controller tables.
 *
 * The N64 tables are four-element arrays indexed by pad: the current buttons at pad_cur (word per pad), the controller
 * state at p1_cur_words (word per pad, p1_cur_words), the stick at pad_sticks (two floats per pad, pad_sticks) and the stick axes at pad_axes
 * (two floats per pad, pad_axes); the model keeps each whole (heap_types.spec). The accessors add the bound check (four pads).
 */
#ifndef PAD_HOMES_H
#define PAD_HOMES_H
#include <stdint.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"

/* current buttons of the pad, pad_cur + 4 * pad (the game reads them as u32) */
static inline u32 pad_buttons_cur(s32 pad)
{
    return pad_cur[NAT_IDX(pad, 4)].buttons;
}

/* stick X of the pad (Y is pad_sticks[pad].y) */
static inline f32 pad_stick_x(s32 pad) { return pad_sticks[NAT_IDX(pad, 4)].x; }

/* controller word of the pad scan, p1_cur_words + 4 * pad */
static inline u32 pad_p1_cur(s32 pad) { return p1_cur_words[NAT_IDX(pad, 4)]; }

/* stick axes of the pad as the scan leaves them: horizontal and vertical */
static inline f32 pad_axis_h(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].h; }
static inline f32 pad_axis_v(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].v; }
#endif
