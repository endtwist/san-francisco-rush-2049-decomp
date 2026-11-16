/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008D870
 *   ROM addr : 0x8008D870   size: 104 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/func_8008D870.c (byte-matched; lock src/blob/func_8008D870.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008D870.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008D870(s16 arg0, s32 arg1, s32 arg2);

/* func_8008D870 @ 0x8008D870: mechanically ported by port.py */
void pp_func_8008D870(s16 arg0, s32 arg1, s32 arg2)
{
    {
        u32 temp_v0;
        u32 new_var;
        if ((arg2 < 0))
            {
                (new_var = (u32)(((u32)(0x8012E700u))));
                (temp_v0 = (u32)(((u32)(((u32)(((((s32)(arg0)) * 68))) * 1u + (u32)(new_var))))));
                pp_st_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(32) * 1u))))), arg1);
                pp_st_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(36) * 1u))))), arg1);
                (new_var = (u32)(((u32)(temp_v0))));
                pp_st_s32((((u32)((((u32)(new_var) + (u32)(40) * 1u))))), arg1);
                pp_st_s32((((u32)((((u32)((((u32)(temp_v0)))) + (u32)(44) * 1u))))), arg1);
                return;
                do
                    {
                    }
                while (0);
            }
        pp_st_s32((((u32)((((u32)((((u32)((0x8012E720u))))) + (u32)(((((((s32)(arg0)) * 68)) + ((arg2 * 4))))) * 1u))))), arg1);
    }
}

PPRet pp_thunk_func_8008D870(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008D870((s16)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008D870 = { "func_8008D870", 0x8008D870u, "iii", 'v', 32, pp_thunk_func_8008D870, 'g' };
