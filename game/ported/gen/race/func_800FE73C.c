/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FE73C
 *   ROM addr : 0x800FE73C   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800FE73C.c (byte-matched; lock src/blob/func_800FE73C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FE73C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800FE73C(void);

/* func_800FE73C @ 0x800FE73C: mechanically ported by port.py */
s32 pp_func_800FE73C(void)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < pp_ld_s32(0x801460F4u)); (i++))
            {
                if (pp_ld_s8(((pp_ld_u32(0x80144C48u) + (u32)(i) * 24u) + 0 /*.active*/)))
                    return 0;
            }
        return 1;
    }
}

PPRet pp_thunk_func_800FE73C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800FE73C();
    return r;
}
const PPPortInfo pp_info_func_800FE73C = { "func_800FE73C", 0x800FE73Cu, "", 'i', 32, pp_thunk_func_800FE73C, 'g' };
