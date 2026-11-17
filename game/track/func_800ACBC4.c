/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800ACBC4
 *   ROM addr : 0x800ACBC4   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800ACBC4.c (byte-matched; lock src/blob/func_800ACBC4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/func_800ACBC4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800ACBC4(u32 arg0, u32 arg1, f32 arg2, u32 arg3);

/* func_800ACBC4 @ 0x800ACBC4: mechanically ported by port.py */
void pp_func_800ACBC4(u32 arg0, u32 arg1, f32 arg2, u32 arg3)
{
    {
        s16 i;
        f32 c;
        i = 0;
        do
            {
                i = (s16)(i + 1);
                c = 1.0f - arg2;
                pp_st_f32(arg3, pp_ld_f32(arg0 + 0 * 4u) * c + pp_ld_f32(arg1 + 0 * 4u) * arg2);
                ({ u32 _o = arg3; arg3 += 4u; _o; });
                ({ u32 _o = arg0; arg0 += 4u; _o; });
                ({ u32 _o = arg1; arg1 += 4u; _o; });
            }
        while (i < 3);
    }
}

PPRet pp_thunk_func_800ACBC4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800ACBC4(a[0].v.i, a[1].v.i, a[2].v.f, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800ACBC4 = { "func_800ACBC4", 0x800ACBC4u, "iifi", 'v', 32, pp_thunk_func_800ACBC4, 'g' };
