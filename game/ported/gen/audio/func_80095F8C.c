/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095F8C
 *   ROM addr : 0x80095F8C   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095F8C.c (byte-matched; lock src/blob/func_80095F8C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095F8C.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80095F8C(u32 arg0);

/* func_80095F8C @ 0x80095F8C: mechanically ported by port.py */
u32 pp_func_80095F8C(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        (var_v0 = (s32)(pp_ld_s32(0x801527C8u)));
        (var_v1 = (s32)(0));
        if ((var_v0 != 0))
            {
                do
                    {
                        if ((((arg0 >= ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((8)) * 1u))))))))) && ((arg0 < ((u32)(pp_ld_u32(((u32)((((u32)(((u32)(var_v0))) + (u32)((16)) * 1u)))))))))))
                            {
                                (var_v1 = (s32)(var_v0));
                            }
                        (var_v0 = (s32)(pp_ld_s32(((u32)((((u32)(((u32)(var_v0))) + (u32)((4)) * 1u)))))));
                    }
                while ((var_v0 != 0));
            }
        return ((u32)(var_v1));
    }
}

PPRet pp_thunk_func_80095F8C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80095F8C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80095F8C = { "func_80095F8C", 0x80095F8Cu, "i", 'i', 32, pp_thunk_func_80095F8C, 'g' };
