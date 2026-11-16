/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E3C0
 *   ROM addr : 0x8008E3C0   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E3C0.c (byte-matched; lock src/blob/func_8008E3C0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008E3C0.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_8008E3C0(u32 arg0);

/* func_8008E3C0 @ 0x8008E3C0: mechanically ported by port.py */
u32 pp_func_8008E3C0(u32 arg0)
{
    {
        u32 temp_v0;
        u32 temp_v1;
        (temp_v1 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u)))))));
        if ((temp_v1 != (((u32)(0)))))
            {
                pp_st_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((20)) * 1u)))), ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((0)) * 1u))))))));
                pp_st_u32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((0)) * 1u)))), ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u))))))));
                if ((((s32)(pp_ld_u8(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u))))))) != 0))
                    {
                        pp_st_s32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((4)) * 1u)))), 0);
                        (temp_v0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))))));
                        if ((temp_v0 != (((u32)(0)))))
                            {
                                pp_st_u32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), temp_v1);
                            }
                    }
                pp_st_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))), temp_v1);
            }
        return temp_v1;
    }
}

PPRet pp_thunk_func_8008E3C0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_8008E3C0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008E3C0 = { "func_8008E3C0", 0x8008E3C0u, "i", 'i', 32, pp_thunk_func_8008E3C0, 'g' };
