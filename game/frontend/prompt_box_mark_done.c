/*
 * prompt_box_mark_done — marks a prompt box slot as answered when a button was pressed.
 *
 * Slot arg2 of player arg1 lives at 0x80153FD8 + 88 * player + 44 * slot. When the slot's pressed word (+32) has any of bits 0 to 2 (A, B, START), it consumes the press
 * (menu_input_sound_play) and sets the slot's first byte to 1.
 *
 * ROM: 0x800DCCE0 (112 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_mark_done(s32 arg1, s32 arg2);

void pp_prompt_box_mark_done(s32 arg1, s32 arg2)
{
    {
        u32 p;
        s32 v;
        p = 0x80153FD8u + (u32)(arg1 * 88) * 1u + (u32)(arg2 * 44) * 1u;
        v = pp_ld_s32(p + 32 * 1u);
        if ((v & 7) != 0)
            {
                pp_call_v(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai((u32)v));
                pp_st_u8(p, 1);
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
