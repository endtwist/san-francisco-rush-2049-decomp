/*
 * sfx_play — plays a sound effect if sound effects are enabled.
 *
 * Returns -1 without doing anything when sfx_enable (s8 0x8010FFC0) is zero or
 * the sound id (arg0) is -1. Otherwise forwards its four arguments unchanged to
 * snd_play and returns the sound handle it returns.
 *
 * ROM: 0x800B61A8 (84 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3);

s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3)
{
    {
        if (LD(g_sfx_enable) == 0)
            {
                return -1;
            }
        if (arg0 == -1)
            {
                return -1;
            }
        return snd_play(arg0, arg1, arg2, arg3);
    }
}

PPRet pp_thunk_sfx_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sfx_play((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_play = { "sfx_play", 0x800B61A8u, "iiii", 'i', 32, pp_thunk_sfx_play, 'g' };
