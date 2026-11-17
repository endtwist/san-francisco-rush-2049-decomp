/*
 * prompt_box_mode_clear — clears the mode of a player's active prompt box.
 *
 * Of the two 44-byte slots of the player (0x80153FD8 + 88 * player) it takes the last one whose mode word (+20) is nonzero and sets that to 0.
 *
 * ROM: 0x800DD45C (80 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_mode_clear(s32 arg0);

void pp_prompt_box_mode_clear(s32 arg0)
{
    {
        s32 i;
        u32 d = 0x80153FD8u + (u32)(arg0 * 88) * 1u;
        for (i = 1; i >= 0; i--)
            {
                if (pp_ld_s32(d + (u32)i * 44u + 20 /*.f14*/) != 0)
                    {
                        pp_st_s32(d + (u32)i * 44u + 20 /*.f14*/, 0);
                        return;
                    }
            }
    }
}

PPRet pp_thunk_prompt_box_mode_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_mode_clear((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_mode_clear = { "prompt_box_mode_clear", 0x800DD45Cu, "i", 'v', 32, pp_thunk_prompt_box_mode_clear, 'g' };
