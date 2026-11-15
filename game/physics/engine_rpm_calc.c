/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : engine_rpm_calc
 *   ROM addr : 0x800AB70C   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/engine_rpm_calc.c (byte-matched; lock src/blob/engine_rpm_calc.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/engine_rpm_calc.c (see docs/058). */
#include "pp_rt.h"

void pp_engine_rpm_calc(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4);

/* engine_rpm_calc @ 0x800AB70C: mechanically ported by port.py */
void pp_engine_rpm_calc(s32 arg0, s32 arg1, s16 arg2, s32 arg3, s32 arg4)
{
    {
        s16 x;
        (x = (s16)(((s16)(arg3))));
        ((s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)(arg0)), pp_ai((u32)(arg1)), pp_ai((u32)(((s32)(x)))), pp_ai((u32)((((((((s32)(arg2)) << 8)) ^ 3840)) | arg4)))));
    }
}

PPRet pp_thunk_engine_rpm_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_engine_rpm_calc((s32)a[0].v.i, (s32)a[1].v.i, (s16)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_engine_rpm_calc = { "engine_rpm_calc", 0x800AB70Cu, "iiiii", 'v', 32, pp_thunk_engine_rpm_calc, 'g' };
