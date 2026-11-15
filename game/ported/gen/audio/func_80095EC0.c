/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095EC0
 *   ROM addr : 0x80095EC0   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095EC0.c (byte-matched; lock src/blob/func_80095EC0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095EC0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80095EC0(u32 arg0, u32 arg1);

/* func_80095EC0 @ 0x80095EC0: mechanically ported by port.py */
void pp_func_80095EC0(u32 arg0, u32 arg1)
{
    {
        s32 new_var2;
        s32 new_var;
        u32 var_v1;
        u32 var_v0;
        u32 temp_a2;
        ;
        (var_v0 = (u32)(((u32)(0))));
        (new_var = (s32)(2147421101));
        (var_v1 = (u32)(arg0));
        if ((((arg1 >> 2)) != ((u32)(0))))
            {
                do
                    {
                        (new_var2 = (s32)(4));
                        (new_var2 = (s32)(1));
                        (var_v0 = (u32)((u32)var_v0 + (u32)(((u32)(new_var2)))));
                        pp_st_s32(var_v1, new_var);
                        (var_v1 += (u32)(new_var2) * 4u);
                    }
                while ((var_v0 < ((arg1 >> 2))));
            }
    }
}

PPRet pp_thunk_func_80095EC0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80095EC0((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80095EC0 = { "func_80095EC0", 0x80095EC0u, "ii", 'v', 32, pp_thunk_func_80095EC0, 'g' };
