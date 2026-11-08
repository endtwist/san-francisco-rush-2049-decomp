/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008A3E4
 *   ROM addr : 0x8008A3E4   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_8008A3E4.c (byte-matched; lock src/blob/func_8008A3E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008A3E4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008A3E4(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* func_8008A3E4 @ 0x8008A3E4: mechanically ported by port.py */
void pp_func_8008A3E4(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    {
        s32 temp_v0;
        s32 temp_v0_2;
        if ((arg0 < 0))
            {
                pp_st_s32(0x8012E60Cu, 0);
            }
        else
            {
                pp_st_s32(0x8012E60Cu, arg0);
            }
        if ((arg1 < 0))
            {
                pp_st_s32(0x8012E668u, 0);
            }
        else
            {
                pp_st_s32(0x8012E668u, arg1);
            }
        (temp_v0 = (s32)((pp_ld_s32(0x8002AFC0u) - 1)));
        if ((temp_v0 < arg2))
            {
                pp_st_s32(0x8012E610u, temp_v0);
            }
        else
            {
                pp_st_s32(0x8012E610u, arg2);
            }
        (temp_v0_2 = (s32)((pp_ld_s32(0x8002AFC4u) - 1)));
        if ((temp_v0_2 < arg3))
            {
                pp_st_s32(0x8012E674u, temp_v0_2);
                return;
            }
        pp_st_s32(0x8012E674u, arg3);
    }
}

PPRet pp_thunk_func_8008A3E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008A3E4((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008A3E4 = { "func_8008A3E4", 0x8008A3E4u, "iiii", 'v', 32, pp_thunk_func_8008A3E4, 'g' };
