/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AED20
 *   ROM addr : 0x800AED20   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/func_800AED20.c (byte-matched; lock src/blob/func_800AED20.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AED20.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800AED20(void);

/* func_800AED20 @ 0x800AED20: mechanically ported by port.py */
u32 pp_func_800AED20(void)
{
    {
        u32 sp1C;
        if ((pp_ld_u32(((u32)((((u32)(((u32)((0x801461B0u)))) + (u32)((8)) * 1u))))) == ((u32)((((u32)(0)))))))
            {
                return ((u32)((((u32)(0)))));
            }
        (sp1C = (u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x801461B0u)))) + (u32)((8)) * 1u)))))));
        pp_call_v(0x8009211Cu, "ii", "func_8009211C", 2, pp_ai((u32)(((u32)(0x801461B0u)))), pp_ai((u32)(pp_ld_u32(((u32)((((u32)(((u32)((0x801461B0u)))) + (u32)((8)) * 1u))))))));
        pp_st_s8(((u32)((((u32)(((u32)(sp1C))) + (u32)((8)) * 1u)))), ((s8)(0)));
        return sp1C;
    }
}

PPRet pp_thunk_func_800AED20(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800AED20();
    return r;
}
const PPPortInfo pp_info_func_800AED20 = { "func_800AED20", 0x800AED20u, "", 'i', 32, pp_thunk_func_800AED20, 'g' };
