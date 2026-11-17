/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sfx_play
 *   ROM addr : 0x800B61A8   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800B61A8.c (byte-matched; lock src/blob/func_800B61A8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/sfx_play.c (see docs/058). */
#include "pp_rt.h"

s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3);

/* sfx_play @ 0x800B61A8: mechanically ported by port.py */
s32 pp_sfx_play(s32 arg0, s32 arg1, s32 arg2, u8 arg3)
{
    {
        if (pp_ld_s8(0x8010FFC0u) == 0)
            {
                return -1;
            }
        if (arg0 == -1)
            {
                return -1;
            }
        return (s32)pp_call_i(0x80092360u, "iiii", "snd_play", 4, pp_ai((u32)arg0), pp_ai((u32)arg1), pp_ai((u32)arg2), pp_ai(arg3));
    }
}

PPRet pp_thunk_sfx_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sfx_play((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sfx_play = { "sfx_play", 0x800B61A8u, "iiii", 'i', 32, pp_thunk_sfx_play, 'g' };
