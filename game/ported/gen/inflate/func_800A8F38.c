/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A8F38
 *   ROM addr : 0x800A8F38   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: inflate
 *   source   : SFRush2049-decomp/src/blob/groups/zlib_deflate/group.c (byte-matched; lock src/blob/groups/zlib_deflate/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A8F38.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A8F38(u32 code, s32 len);

/* func_800A8F38 @ 0x800A8F38: mechanically ported by port.py */
u32 pp_func_800A8F38(u32 code, s32 len)
{
    {
        u32 res = (u32)(((u32)(0)));
        do
            {
                (res = (u32)((u32)res | (u32)((code & ((u32)(1))))));
                ((code = (u32)((u32)code >> (1))), (res = (u32)((u32)res << (1))));
            }
        while (((--len) > 0));
        return (res >> 1);
    }
}

PPRet pp_thunk_func_800A8F38(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A8F38((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A8F38 = { "func_800A8F38", 0x800A8F38u, "ii", 'i', 32, pp_thunk_func_800A8F38, 'g' };
