/*
 * pad_homes.h -- where the native model keeps the per-pad words of the controller tables.
 *
 * The N64 tables are four-element arrays indexed by pad: the current buttons at pad_cur (word per pad, pad_cur: pads 2 and 3 are the bytes of car_model_slots[2]), the controller
 * state at p1_cur_words (word per pad, p1_cur_words), the stick at pad_sticks (two floats per pad, pad_sticks) and the stick axes at pad_axes
 * (two floats per pad, pad_axes); the model keeps each whole (heap_types.spec). The accessors add the bound check (four pads). Pad 3's word shares the bytes of
 * the data member of slot -1 of car_model_slots (a pointer member in the model, as the ROM's table overlaps it): the word is held in that member
 * as the integer it is, and is never followed.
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
    switch (NAT_IDX(pad, 4)) {
    case 0: return pad_cur[0].buttons;
    case 1: return pad_cur[1].buttons;
    case 2: return (u32)car_model_slots[2].active << 24 | (u32)car_model_slots[2].marker << 16 | car_model_slots[2].value;   /* 0x8013FED8 */
    default: return (u32)(uintptr_t)car_model_slots[2].data;                                                                /* 0x8013FEDC */
    }
}

/* stick X of the pad (Y is pad_sticks[pad].y) */
static inline f32 pad_stick_x(s32 pad) { return pad_sticks[NAT_IDX(pad, 4)].x; }

/* controller word of the pad scan, p1_cur_words + 4 * pad */
static inline u32 pad_p1_cur(s32 pad) { return p1_cur_words[NAT_IDX(pad, 4)]; }

/* stick axes of the pad as the scan leaves them: horizontal and vertical */
static inline f32 pad_axis_h(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].h; }
static inline f32 pad_axis_v(s32 pad) { return pad_axes[NAT_IDX(pad, 4)].v; }
#endif
