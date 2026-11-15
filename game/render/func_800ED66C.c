/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800ED66C
 *   ROM addr : 0x800ED66C   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800ED66C.c (byte-matched; lock src/blob/func_800ED66C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800ED66C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800ED66C(f32 x);

/* func_800ED66C @ 0x800ED66C: mechanically ported by port.py */
void pp_func_800ED66C(f32 x)
{
    {
        pp_st_f32(0x80114748u, x);
        if (((x < 0x0.0p+0f) || (x >= 0x1.fe00000000000p+7f)))
            {
                ({ u32 _t1 = 0x80149B88u; pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) & (u32)(((u32)((~32)))))); });
            }
        else
            {
                ({ u32 _t2 = 0x80149B88u; pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) | (u32)(((u32)(32))))); });
                pp_call_v(0x8008A38Cu, "i", "func_8008A38C", 1, pp_ai((u32)(((u16)(pp_f2i_u32(x))))));
            }
    }
}

PPRet pp_thunk_func_800ED66C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800ED66C((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_800ED66C = { "func_800ED66C", 0x800ED66Cu, "f", 'v', 32, pp_thunk_func_800ED66C, 'g' };
