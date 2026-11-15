/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : osPfsReAllocate   (really osGetThreadPri (returns thread->priority))
 *   ROM addr : 0x8000BE50   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_c990.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

s32 pp_osPfsReAllocate(u32 thread);

/* osPfsReAllocate @ 0x8000BE50: mechanically ported by port.py */
s32 pp_osPfsReAllocate(u32 thread)
{
    {
        if ((thread == ((u32)((((u32)(0)))))))
            {
                (thread = (u32)(pp_ld_u32(0x8002C3E0u)));
            }
        return pp_ld_s32((thread + 20 /*OSThread_s.id*/));
    }
}

PPRet pp_thunk_osPfsReAllocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_osPfsReAllocate((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_osPfsReAllocate = { "osPfsReAllocate", 0x8000BE50u, "i", 'i', 32, pp_thunk_osPfsReAllocate, 'g' };
