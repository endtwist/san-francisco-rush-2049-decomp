/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C7200
 *   ROM addr : 0x800C7200   size: 256 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/codex_func_800C7200_2/group.c (byte-matched; lock src/blob/groups/codex_func_800C7200_2/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C7200.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800C7200(void);

/* func_800C7200 @ 0x800C7200: mechanically ported by port.py */
u32 pp_func_800C7200(void)
{
    {
        u32 var_a0;
        s32 var_v1;
        (var_v1 = (s32)(0));
        (var_a0 = (u32)(((u32)(0x8013F1F8u))));
loop_1:
        if ((pp_ld_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((0)) * 1u))))) == (((u32)(0)))))
            {
                pp_st_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((0)) * 1u)))), ((u32)((((u32)(((var_v1 * 44))) * 1u + (u32)(((u32)(0x8013F390u))))))));
                return var_a0;
            }
        if ((pp_ld_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((4)) * 1u))))) == (((u32)(0)))))
            {
                pp_st_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((4)) * 1u)))), ((u32)((((u32)((((var_v1 * 44)) + 44)) * 1u + (u32)(((u32)(0x8013F390u))))))));
                return ((u32)((((u32)(((u32)(var_a0))) + (u32)(4) * 1u))));
            }
        if ((pp_ld_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((8)) * 1u))))) == (((u32)(0)))))
            {
                pp_st_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((8)) * 1u)))), ((u32)((((u32)((((var_v1 * 44)) + 88)) * 1u + (u32)(((u32)(0x8013F390u))))))));
                return ((u32)((((u32)(((u32)(var_a0))) + (u32)(8) * 1u))));
            }
        if ((pp_ld_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((12)) * 1u))))) == (((u32)(0)))))
            {
                pp_st_u32(((u32)((((u32)(((u32)(var_a0))) + (u32)((12)) * 1u)))), ((u32)((((u32)((((var_v1 * 44)) + 132)) * 1u + (u32)(((u32)(0x8013F390u))))))));
                return ((u32)((((u32)(((u32)(var_a0))) + (u32)(12) * 1u))));
            }
        (var_v1 = (s32)((s32)var_v1 + (s32)(4)));
        (var_a0 = (u32)(((u32)((((u32)(((u32)(var_a0))) + (u32)(16) * 1u))))));
        if ((var_v1 == 64))
            {
                goto exhausted;
            }
        goto loop_1;
exhausted:
        ;
    }
}

PPRet pp_thunk_func_800C7200(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800C7200();
    return r;
}
const PPPortInfo pp_info_func_800C7200 = { "func_800C7200", 0x800C7200u, "", 'i', 32, pp_thunk_func_800C7200, 'g' };
