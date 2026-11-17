/*
 * player_state_get — returns one player's resource slot state.
 *
 * Reads the state byte (slot +1) of player index's resource slot; the 20-byte
 * slot entries start at 0x80156D38. It calls res_debug_hook first, which has no
 * effect in this build.
 *
 * ROM: 0x800AC898 (60 bytes)
 */
#include "pp_rt.h"

static void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2);
s8 pp_player_state_get(s32 index);

static
void pp_res_debug_hook(s32 arg0, s32 arg1, s32 arg2)
{
    {
        s32 t;
        if (arg0)
            {
            }
        if (arg1)
            {
            }
        t = !arg2;
        if (arg2 != 0)
            {
                if (t)
                    {
                    }
                if (t)
                    {
                    }
            }
        if (t)
            {
            }
    }
}

s8 pp_player_state_get(s32 index)
{
    {
        pp_res_debug_hook(index, 0, 0);
        return pp_ld_s8(0x80156D38u + (u32)index * 20u + 1 /*ResSlot.state*/);
    }
}

PPRet pp_thunk_player_state_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_player_state_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_player_state_get = { "player_state_get", 0x800AC898u, "i", 'i', 8, pp_thunk_player_state_get, 'g' };
