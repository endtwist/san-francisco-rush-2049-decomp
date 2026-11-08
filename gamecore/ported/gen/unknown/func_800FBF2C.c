/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FBF2C
 *   ROM addr : 0x800FBF2C   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBF2C.c (byte-matched; lock src/blob/func_800FBF2C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FBF2C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FBF2C(void);

/* func_800FBF2C @ 0x800FBF2C: mechanically ported by port.py */
void pp_func_800FBF2C(void)
{
    {
        pp_st_s16(0x80152032u, ((s16)(pp_f2i_s32(((pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0) + pp_ld_f32(0x801247F8u)))))));
        if ((((s32)(pp_ld_s16(0x80152032u))) <= 0))
            {
                pp_st_s32(0x801174B8u, 1048576);
            }
    }
}

PPRet pp_thunk_func_800FBF2C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FBF2C();
    return r;
}
const PPPortInfo pp_info_func_800FBF2C = { "func_800FBF2C", 0x800FBF2Cu, "", 'v', 32, pp_thunk_func_800FBF2C, 'g' };
