/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BEA6C
 *   ROM addr : 0x800BEA6C   size: 52 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA6C.c (byte-matched; lock src/blob/func_800BEA6C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BEA6C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BEA6C(void);

/* func_800BEA6C @ 0x800BEA6C: mechanically ported by port.py */
void pp_func_800BEA6C(void)
{
    {
        u32 var_v0;
        (var_v0 = (u32)(pp_ld_u32(0x80143FD8u)));
        if ((var_v0 != ((u32)((((u32)(0)))))))
            {
                do
                    {
                        pp_st_s8(((u32)((((u32)(((u32)(var_v0))) + (u32)((100)) * 1u)))), ((s8)(2)));
                        pp_st_s32((var_v0 + 96 /*.unk60*/), (-1));
                        (var_v0 = (u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((0)) * 1u)))))));
                    }
                while ((var_v0 != ((u32)((((u32)(0)))))));
            }
    }
}

PPRet pp_thunk_func_800BEA6C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BEA6C();
    return r;
}
const PPPortInfo pp_info_func_800BEA6C = { "func_800BEA6C", 0x800BEA6Cu, "", 'v', 32, pp_thunk_func_800BEA6C, 'g' };
