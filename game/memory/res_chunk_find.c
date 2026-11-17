/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : res_chunk_find
 *   ROM addr : 0x80096B00   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80096B00.c (byte-matched; lock src/blob/func_80096B00.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/memory/res_chunk_find.c (see docs/058). */
#include "pp_rt.h"

u32 pp_res_chunk_find(u32 h, s32 arg1);

/* res_chunk_find @ 0x80096B00: mechanically ported by port.py */
u32 pp_res_chunk_find(u32 h, s32 arg1)
{
    {
        s32 i;
        if (h == 0)
            {
                return 0;
            }
        for (i = 0; i < pp_ld_s32(h + 4 /*.count*/); i++)
            {
                if (pp_ld_s32(pp_ld_u32(h + 8 /*.tbl*/) + (u32)i * 12u + 0 /*.key*/) == arg1)
                    {
                        return pp_ld_u32(h + 8 /*.tbl*/) + (u32)i * 12u;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_res_chunk_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_res_chunk_find(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_chunk_find = { "res_chunk_find", 0x80096B00u, "ii", 'i', 32, pp_thunk_res_chunk_find, 'g' };
