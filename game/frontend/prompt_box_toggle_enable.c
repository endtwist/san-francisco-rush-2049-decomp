/*
 * prompt_box_toggle_enable — handles left/right and A on a prompt box slot.
 *
 * For slot arg1 of player arg0 (0x80153FD8 + 88 * player + 44 * slot): left or right (bits 0x400, 0x800 of the pressed word +32) flip the slot's enable byte (+1) and make the pad sound; A (bit 2) plays
 * sound 37 and sets the slot's first byte to 1.
 *
 * ROM: 0x800DCD58 (156 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1);

void pp_prompt_box_toggle_enable(s32 arg0, s32 arg1)
{
    {
        s32 temp_s0;
        u32 temp_s1;
        temp_s1 = (u32)(arg0 * 88 + arg1 * 44) * 1u + 0x80153FD8u;
        temp_s0 = pp_ld_s32(temp_s1 + 32 * 1u);
        if (temp_s0 & 3072)
            {
                pp_call_v(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai((u32)pp_ld_s32(temp_s1 + 32 * 1u)));
                pp_st_s8(temp_s1 + 1 * 1u, (s8)!pp_ld_s8(temp_s1 + 1 * 1u));
            }
        if (pp_ld_s32(temp_s1 + 32 * 1u) & 2)
            {
                (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai(37), pp_ai(0), pp_ai(1), pp_ai(0u));
                pp_st_s8(temp_s1 + 0 * 1u, 1);
            }
    }
}

PPRet pp_thunk_prompt_box_toggle_enable(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_toggle_enable((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_toggle_enable = { "prompt_box_toggle_enable", 0x800DCD58u, "ii", 'v', 32, pp_thunk_prompt_box_toggle_enable, 'g' };
