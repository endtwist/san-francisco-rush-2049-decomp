/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7D6C
 *   ROM addr : 0x800A7D6C   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7D6C.c (byte-matched; lock src/blob/func_800A7D6C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A7D6C.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A7D6C(void);

/* func_800A7D6C @ 0x800A7D6C: mechanically ported by port.py */
u32 pp_func_800A7D6C(void)
{
    {
        u32 e;
        pp_st_s32(0x80156BACu, (pp_ld_s32(0x80156BACu) + 1));
        if ((pp_ld_s32(0x80156BD0u) < pp_ld_s32(0x80156BACu)))
            {
                pp_st_s32(0x80156BD0u, pp_ld_s32(0x80156BACu));
            }
        (e = (u32)(((u32)((((u32)(0x8015F740u)))) + (u32)(pp_ld_s32(0x80156BACu)) * 48u)));
        pp_st_f32((e + 36 /*.f24*/), 0x0.0p+0f);
        pp_st_f32((e + 40 /*.f28*/), 0x0.0p+0f);
        pp_st_f32((e + 44 /*.f2C*/), 0x0.0p+0f);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)(e)))));
        return ((u32)(e));
    }
}

PPRet pp_thunk_func_800A7D6C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A7D6C();
    return r;
}
const PPPortInfo pp_info_func_800A7D6C = { "func_800A7D6C", 0x800A7D6Cu, "", 'i', 32, pp_thunk_func_800A7D6C, 'g' };
