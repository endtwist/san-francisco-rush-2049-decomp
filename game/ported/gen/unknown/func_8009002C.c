/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8009002C
 *   ROM addr : 0x8009002C   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8009002C.c (byte-matched; lock src/blob/func_8009002C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8009002C.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_8009002C(s16 arg0);

/* func_8009002C @ 0x8009002C: mechanically ported by port.py */
s16 pp_func_8009002C(s16 arg0)
{
    {
        s16 new_var;
        s32 var_v1;
        u32 var_a1;
        (var_v1 = (s32)(0));
        (new_var = (s16)(arg0));
        if ((pp_ld_s32(0x80156990u) > 0))
            {
                (var_a1 = (u32)(0x8012E700u));
loop_2:
                if ((((s32)(new_var)) == ((s32)(pp_ld_s16((((u32)((((u32)((((u32)(var_a1)))) + (u32)(22) * 1u))))))))))
                    {
                        (new_var = (s16)(((s16)(var_v1))));
                        return new_var;
                    }
                (var_v1 = (s32)((s32)var_v1 + (s32)(1)));
                (var_a1 = (u32)(((u32)(var_a1) + (u32)(17) * 4u)));
                if ((var_v1 < pp_ld_s32(0x80156990u)))
                    goto loop_2;
            }
        return ((s16)((-1)));
    }
}

PPRet pp_thunk_func_8009002C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8009002C((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8009002C = { "func_8009002C", 0x8009002Cu, "i", 'i', 16, pp_thunk_func_8009002C, 'g' };
