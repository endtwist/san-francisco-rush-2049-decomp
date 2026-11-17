/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : heap_find
 *   ROM addr : 0x80095F8C   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095F8C.c (byte-matched; lock src/blob/func_80095F8C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/heap_find.c (see docs/058). */
#include "pp_rt.h"

u32 pp_heap_find(u32 arg0);

/* heap_find @ 0x80095F8C: mechanically ported by port.py */
u32 pp_heap_find(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801527C8u);
        var_v1 = 0;
        if (var_v0 != 0)
            {
                do
                    {
                        if (arg0 >= pp_ld_u32((u32)var_v0 + 8 * 1u) && arg0 < pp_ld_u32((u32)var_v0 + 16 * 1u))
                            {
                                var_v1 = var_v0;
                            }
                        var_v0 = pp_ld_s32((u32)var_v0 + 4 * 1u);
                    }
                while (var_v0 != 0);
            }
        return (u32)var_v1;
    }
}

PPRet pp_thunk_heap_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_find(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_find = { "heap_find", 0x80095F8Cu, "i", 'i', 32, pp_thunk_heap_find, 'g' };
