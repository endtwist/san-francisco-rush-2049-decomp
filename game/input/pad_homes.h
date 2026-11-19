/*
 * pad_homes.h -- where the native model keeps the per-pad words of the controller tables.
 *
 * The N64 tables are four-element arrays indexed by pad: the current buttons at 0x8013FED0 (word per pad, pad_cur), the controller
 * state at 0x80156978 (word per pad, p1_cur_words), the stick at 0x80140620 (two floats per pad, pad_sticks) and the stick axes at 0x80156958
 * (two floats per pad, pad_axes); the model keeps each whole (heap_types.spec). The accessors add the bound check (four pads).
 */
#ifndef PAD_HOMES_H
#define PAD_HOMES_H
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"

/* current buttons of the pad, 0x8013FED0 + 4 * pad (the game reads them as u32) */
static inline u32 pad_buttons_cur(s32 pad) { return pad_cur[NAT_IDX(pad, 4)]; }

/* stick X of the pad (Y is pad_sticks[pad].y) */
static inline f32 pad_stick_x(s32 pad) { return pad_sticks[NAT_IDX(pad, 4)].x; }

/* controller word of the pad scan, 0x80156978 + 4 * pad */
static inline u32 pad_p1_cur(s32 pad) { return p1_cur_words[NAT_IDX(pad, 4)]; }

/* stick axes of the pad as the scan leaves them: horizontal and vertical */
static inline f32 pad_axis_h(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].h; }
static inline f32 pad_axis_v(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].v; }
#endif
