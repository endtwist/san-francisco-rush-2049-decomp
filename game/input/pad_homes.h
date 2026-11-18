/*
 * pad_homes.h -- where the native model keeps the per-pad words of the controller tables.
 *
 * The N64 tables are four-element arrays indexed by pad: the current buttons at 0x8013FED0 (word per pad), the controller
 * state at 0x80156978 (word per pad), the stick X at 0x80140620 (one float every 8 bytes) and the stick axes at 0x80156958 (two
 * floats per pad). The generated model (game/native/types.h) cuts these arrays where a larger block overlaps them, so
 * element 0 and elements 1..3 of one table are members of different globals. Each accessor below returns the member that holds
 * the element: one place for the cut, so the day the model keeps the array whole only this file changes. The bound
 * check is the audit's PTR_ARITH rule (four pads).
 */
#ifndef PAD_HOMES_H
#define PAD_HOMES_H
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"

/* current buttons of the pad, 0x8013FED0 + 4 * pad (the game reads them as u32) */
static inline u32 pad_buttons_cur(s32 pad)
{
    switch (NAT_IDX(pad, 4)) {
    case 0: return (u32)race_over.unk_0_5;
    case 1: return (u32)unk_8013FED4[0];
    case 2: return (u32)unk_8013FED4[1];
    default: return (u32)unk_8013FED4[2];
    }
}

/* stick X of the pad, 0x80140620 + 8 * pad (Y is fstick[pad].unk_4, which the model keeps whole) */
static inline f32 pad_stick_x(s32 pad)
{
    switch (NAT_IDX(pad, 4)) {
    case 0: return scenery_off.stick_x;
    case 1: return unk_801403DC.unk_24C[0];
    case 2: return unk_801403DC.unk_24C[1];
    default: return unk_801403DC.unk_24C[2];
    }
}

/* controller words of the pad scan, 0x80156978 + 4 * pad (the model's p1_cur holds pad 0; pads 1..3 sit in bigger blocks) */
static inline u32 pad_p1_cur(s32 pad)
{
    switch (NAT_IDX(pad, 4)) {
    case 0: return p1_cur[0].buttons;
    case 1: return track_801527A4.flags_a;
    case 2: return (u32)unk_801551EC.unk_1794;
    default: return (u32)unk_801551EC.unk_1798;
    }
}

/* stick axes of the pad as the scan leaves them, 0x80156958 + 8 * pad (horizontal) and + 4 (vertical) */
static inline f32 pad_axis_h(s32 pad)
{
    switch (NAT_IDX(pad, 4)) {
    case 0: return track_801527A4.unk_0_41B4;
    case 1: return unk_801551EC.unk_1774[0];
    case 2: return unk_801551EC.unk_1774[2];
    default: return unk_801551EC.unk_1774[4];
    }
}

static inline f32 pad_axis_v(s32 pad)
{
    switch (NAT_IDX(pad, 4)) {
    case 0: return track_801527A4.unk_4_41B8;
    case 1: return unk_801551EC.unk_1774[1];
    case 2: return unk_801551EC.unk_1774[3];
    default: return unk_801551EC.unk_1774[5];
    }
}
#endif
