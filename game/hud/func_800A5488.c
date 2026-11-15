/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A5488
 *   ROM addr : 0x800A5488   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A5488.c (byte-matched; lock src/blob/func_800A5488.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A5488.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A5488(void);

/* func_800A5488 @ 0x800A5488: mechanically ported by port.py */
void pp_func_800A5488(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 200); (i++))
            {
                pp_st_s32(((0x80149450u) + (u32)(i) * 4u), ((s32)((((u32)((0x80146210u)) + (u32)(((i << 6))) * 1u)))));
            }
        pp_st_s32(0x80149788u, 0);
        pp_st_s32(0x801146E8u, 0);
    }
}

PPRet pp_thunk_func_800A5488(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A5488();
    return r;
}
const PPPortInfo pp_info_func_800A5488 = { "func_800A5488", 0x800A5488u, "", 'v', 32, pp_thunk_func_800A5488, 'g' };
