/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A79B8
 *   ROM addr : 0x800A79B8   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A79B8.c (byte-matched; lock src/blob/func_800A79B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A79B8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A79B8(s32 index, s32 halfword, u32 word);

/* func_800A79B8 @ 0x800A79B8: mechanically ported by port.py */
void pp_func_800A79B8(s32 index, s32 halfword, u32 word)
{
    {
        u32 r = (u32)((0x8012E700u + (u32)(index) * 68u));
        pp_st_s16((r + 26 /*.field1A*/), ((s16)(halfword)));
        pp_st_u32((r + 28 /*.field1C*/), word);
    }
}

PPRet pp_thunk_func_800A79B8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A79B8((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A79B8 = { "func_800A79B8", 0x800A79B8u, "iii", 'v', 32, pp_thunk_func_800A79B8, 'g' };
