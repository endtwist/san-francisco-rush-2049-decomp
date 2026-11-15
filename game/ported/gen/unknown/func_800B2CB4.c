/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B2CB4
 *   ROM addr : 0x800B2CB4   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B2CB4.c (byte-matched; lock src/blob/func_800B2CB4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B2CB4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B2CB4(u32 id);

/* func_800B2CB4 @ 0x800B2CB4: mechanically ported by port.py */
void pp_func_800B2CB4(u32 id)
{
    {
        s32 i;
        u32 p = (u32)(pp_ld_u32(0x801525ECu));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16(0x8015267Cu)))); ((i++), ({ u32 _o = p; p += 32u; _o; })))
            {
                if ((((u32)(pp_ld_u16((p + 0 /*.id*/)))) == id))
                    pp_st_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16((p + 2 /*.slot*/))) * 24u) + 0 /*.mode*/), ((u16)(15)));
            }
    }
}

PPRet pp_thunk_func_800B2CB4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B2CB4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B2CB4 = { "func_800B2CB4", 0x800B2CB4u, "i", 'v', 32, pp_thunk_func_800B2CB4, 'g' };
