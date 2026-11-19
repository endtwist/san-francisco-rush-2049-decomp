/*
 * prompt_box_mark_done — marks a prompt box slot as answered when a button was pressed.
 *
 * Slot arg2 of player arg1 lives at 0x80153FD8 + 88 * player + 44 * slot. When the slot's pressed word (+32) has any of bits 0 to 2 (A, B, START), it consumes the press
 * (menu_input_sound_play) and sets the slot's first byte to 1.
 *
 * ROM: 0x800DCCE0 (112 bytes)
 * Native: the 88-byte player record of arr_80153FD8 holds two 44-byte slots; slot 0 is the generated members, slot 1 the extension members (heap_types.spec). arg1 * 2 + arg2 is the flat slot number (the original addressed 88 * player + 44 * slot, so a slot of 2 or more is the next player's), an index outside the eight slots is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_prompt_box_mark_done(s32 arg1, s32 arg2);

void pp_prompt_box_mark_done(s32 arg1, s32 arg2)
{
    s32 flat = arg1 * 2 + arg2;     /* slot number over the 4 x 2 slots */
    arr_80153FD8_t *box;
    s32 v;

    box = &NAT_AT(arr_80153FD8, flat >> 1);     /* a slot outside the eight is a fault */
    v = (flat & 1) ? box->slot1_pressed : box->unk_20_vj_unk_20;
    if ((v & 7) != 0) {
        menu_input_sound_play(v);
        if (flat & 1) {
            box->slot1_busy = 1;
        } else {
            box->busy_vj_busy = 1;
        }
    }
}

PPRet pp_thunk_prompt_box_mark_done(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_mark_done((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_mark_done = { "prompt_box_mark_done", 0x800DCCE0u, "ii", 'v', 32, pp_thunk_prompt_box_mark_done, 'g' };
