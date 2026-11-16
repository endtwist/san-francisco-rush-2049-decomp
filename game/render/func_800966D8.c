/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800966D8
 *   ROM addr : 0x800966D8   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800966D8.c (byte-matched; lock src/blob/func_800966D8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800966D8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800966D8(s32 arg0, s32 arg1);

/* func_800966D8 @ 0x800966D8: mechanically ported by port.py */
void pp_func_800966D8(s32 arg0, s32 arg1)
{
    {
        s32 temp_a0_2;
        s16 new_var;
        s32 new_var2;
        s32 var_v0;
        s32 temp_a0;
        s32 keep;
        (var_v0 = (s32)(((s32)((((u32)(arg0)) | 2147483648u)))));
        (new_var2 = (s32)(6));
loop_1:
        (temp_a0 = (s32)(((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(6) * 1u))))))))));
        (keep = (s32)(temp_a0));
        if (arg1)
            {
            }
        if ((!((((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(6) * 1u)))))))) & 16384))))
            {
                pp_st_u16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(6) * 1u))))), ((u16)(((((s32)(pp_ld_u16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(6) * 1u)))))))) | 16384)))));
                if ((arg1 != 0))
                    {
                        (temp_a0_2 = (s32)((temp_a0 & 511)));
                        if ((temp_a0_2 != 0))
                            {
                                pp_st_s16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(8) * 1u))))), ((s16)(((((((temp_a0_2 << 5)) - ((s32)(((new_var = (s16)(pp_ld_s16((((u32)((((u32)((((u32)(var_v0)))) + (u32)(8) * 1u))))))))))))) & 65535)))));
                            }
                    }
            }
        if ((keep & 32768))
            {
                (var_v0 = (s32)((s32)var_v0 + (s32)(16)));
                goto loop_1;
            }
    }
}

PPRet pp_thunk_func_800966D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800966D8((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800966D8 = { "func_800966D8", 0x800966D8u, "ii", 'v', 32, pp_thunk_func_800966D8, 'g' };
