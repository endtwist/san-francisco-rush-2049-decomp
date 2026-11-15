/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80091B00
 *   ROM addr : 0x80091B00   size: 168 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_slot18_alloc/func_80091B00.c (byte-matched; lock src/blob/groups/frontier_slot18_alloc/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80091B00.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80091B00(void);

/* func_80091B00 @ 0x80091B00: mechanically ported by port.py */
u32 pp_func_80091B00(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 128); (i++))
            {
                if ((((s32)(pp_ld_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Slot18.f3*/)))) == 0))
                    {
                        pp_st_s8(((0x80142DD8u + (u32)(i) * 24u) + 3 /*Slot18.f3*/), ((s8)(1)));
                        pp_st_s16(((0x80142DD8u + (u32)(i) * 24u) + 0 /*Slot18.f0*/), ((s16)((-1))));
                        return ((u32)((0x80142DD8u + (u32)(i) * 24u)));
                    }
            }
        return ((u32)(0));
    }
}

PPRet pp_thunk_func_80091B00(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80091B00();
    return r;
}
const PPPortInfo pp_info_func_80091B00 = { "func_80091B00", 0x80091B00u, "", 'i', 32, pp_thunk_func_80091B00, 'g' };
