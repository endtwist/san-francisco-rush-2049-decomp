/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80096BBC
 *   ROM addr : 0x80096BBC   size: 108 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80096BBC.c (byte-matched; lock src/blob/func_80096BBC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80096BBC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80096BBC(u32 arg0, s32 arg1, s32 arg2);

/* func_80096BBC @ 0x80096BBC: mechanically ported by port.py */
void pp_func_80096BBC(u32 arg0, s32 arg1, s32 arg2)
{
    {
        u32 temp_v0;
        u32 temp_v1;
        s32 temp_t2;
        s32 temp_t9;
        s32 var_a3;
        s32 var_v1;
        u32 temp_v0_2;
        (temp_v0 = (u32)(((u32)((arg1 + arg2)))));
        if ((arg0 != (((u32)(0)))))
            {
                (temp_v0_2 = (u32)(((u32)((pp_ld_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(8) * 1u)))))) + var_v1)))));
                pp_st_u32((((u32)((((u32)((((u32)(arg0)))) + (u32)(0) * 1u))))), temp_v0);
                (var_a3 = (s32)(0));
                ({ u32 _t1 = temp_v0; pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) + (s32)(arg2))); });
                (temp_v1 = (u32)(pp_ld_u32((((u32)((((u32)((((u32)(arg0)))) + (u32)(0) * 1u))))))));
                pp_st_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(8) * 1u))))), ((s32)(pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(0) * 1u)))))))));
                pp_st_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(4) * 1u))))), pp_ld_s32((((u32)((((u32)((((u32)(temp_v1)))) + (u32)(4) * 1u)))))));
                if ((pp_ld_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(4) * 1u)))))) > 0))
                    {
                        (var_v1 = (s32)(0));
                        do
                            {
                                (var_a3 = (s32)((s32)var_a3 + (s32)(1)));
                                (temp_v0_2 = (u32)(((u32)((pp_ld_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(8) * 1u)))))) + var_v1)))));
                                (var_v1 = (s32)((s32)var_v1 + (s32)(12)));
                                ({ u32 _t2 = (((u32)((((u32)((((u32)(temp_v0_2)))) + (u32)(4) * 1u))))); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) + (s32)(arg2))); });
                            }
                        while ((var_a3 < pp_ld_s32((((u32)((((u32)((((u32)(arg0)))) + (u32)(4) * 1u))))))));
                    }
            }
    }
}

PPRet pp_thunk_func_80096BBC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80096BBC((u32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80096BBC = { "func_80096BBC", 0x80096BBCu, "iii", 'v', 32, pp_thunk_func_80096BBC, 'g' };
