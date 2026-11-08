/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : viDeadlinePassed   (scheduler VI deadline test)
 *   ROM addr : 0x800015BC   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_1050.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.1 (c17a3b7533) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

s32 pp_viDeadlinePassed(void);

/* viDeadlinePassed @ 0x800015BC: mechanically ported by port.py */
s32 pp_viDeadlinePassed(void)
{
    {
        return (((pp_ld_s32(0x8002EB9Cu) - pp_ld_s32(0x8002EB64u))) < 1);
    }
}

PPRet pp_thunk_viDeadlinePassed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_viDeadlinePassed();
    return r;
}
const PPPortInfo pp_info_viDeadlinePassed = { "viDeadlinePassed", 0x800015BCu, "", 'i', 32, pp_thunk_viDeadlinePassed, 'g' };
