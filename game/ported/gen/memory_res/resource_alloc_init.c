/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : resource_alloc_init
 *   ROM addr : 0x8010FC80   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: memory_res
 *   source   : SFRush2049-decomp/src/blob/resource_alloc_init.c (byte-matched; lock src/blob/resource_alloc_init.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/resource_alloc_init.c (see docs/058). */
#include "pp_rt.h"

u32 pp_resource_alloc_init(s32 arg0, s32 arg1);

/* resource_alloc_init @ 0x8010FC80: mechanically ported by port.py */
u32 pp_resource_alloc_init(s32 arg0, s32 arg1)
{
    {
        u32 temp_v0;
        (temp_v0 = (u32)(pp_call_i(0x80097470u, "ii", "audio_dma_sync", 2, pp_ai((u32)(0)), pp_ai((u32)(arg0)))));
        pp_call_v(0x800962D4u, "ii", "audio_loop_control", 2, pp_ai((u32)(((u32)(temp_v0)))), pp_ai((u32)(0)));
        return temp_v0;
    }
}

PPRet pp_thunk_resource_alloc_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_resource_alloc_init((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_resource_alloc_init = { "resource_alloc_init", 0x8010FC80u, "ii", 'i', 32, pp_thunk_resource_alloc_init, 'g' };
