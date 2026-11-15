/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F084C
 *   ROM addr : 0x800F084C   size: 200 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F084C.c (byte-matched; lock src/blob/func_800F084C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F084C.c (see docs/058). */
#include "pp_rt.h"

u8 pp_func_800F084C(s32 arg);

/* func_800F084C @ 0x800F084C: mechanically ported by port.py */
u8 pp_func_800F084C(s32 arg)
{
    PP_FRAME(_fp, 88);
    {
        u8 r;
        u32 p;
        pp_copy((_fp + 0), 0x801149B4u, 88u);
        (r = (u8)(((u8)(0))));
        (p = (u32)(((_fp + 0) + 0 /*.p*/)));
        for (; (((s32)(pp_ld_u8(pp_ld_u32(p)))) != 0); ({ u32 _o = p; p += 4u; _o; }))
            {
                (r = (u8)((s32)r | (s32)(((s32)(((u8)pp_call_i(0x800F0674u, "ii", "func_800F0674", 2, pp_ai((u32)(pp_ld_u32(p))), pp_ai((u32)(arg)))))))));
            }
        return r;
    }
}

PPRet pp_thunk_func_800F084C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800F084C((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F084C = { "func_800F084C", 0x800F084Cu, "i", 'i', 8, pp_thunk_func_800F084C, 'g' };
