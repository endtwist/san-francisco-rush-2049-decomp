/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E5C9C
 *   ROM addr : 0x800E5C9C   size: 200 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E5C9C.c (byte-matched; lock src/blob/func_800E5C9C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E5C9C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E5C9C(u32 object);

/* func_800E5C9C @ 0x800E5C9C: mechanically ported by port.py */
void pp_func_800E5C9C(u32 object)
{
    {
        s32 value = (s32)(((s32)(pp_ld_s16(((u32)((((u32)(((u32)(object))) + (u32)((2000)) * 1u))))))));
        s32 magnitude;
        if ((value >= 0))
            (magnitude = (s32)(value));
        else
            (magnitude = (s32)((-value)));
        if (((magnitude < 1000) && (pp_ld_f32(((u32)((((u32)(((u32)(object))) + (u32)((1836)) * 1u))))) < pp_ld_f32(0x80124484u))))
            pp_st_f32(((u32)((((u32)(((u32)(object))) + (u32)((1828)) * 1u)))), 0x1.0000000000000p+0f);
        else
            if ((pp_ld_f32(((u32)((((u32)(((u32)(object))) + (u32)((1832)) * 1u))))) > pp_ld_f32(0x80124488u)))
                {
                    if ((magnitude < 4000))
                        pp_st_f32(((u32)((((u32)(((u32)(object))) + (u32)((1828)) * 1u)))), 0x1.0000000000000p+0f);
                    else
                        if ((magnitude >= 5000))
                            pp_st_f32(((u32)((((u32)(((u32)(object))) + (u32)((1828)) * 1u)))), 0x0.0p+0f);
                        else
                            pp_st_f32(((u32)((((u32)(((u32)(object))) + (u32)((1828)) * 1u)))), (((f32)(((5000 - magnitude)))) * pp_ld_f32(0x8012448Cu)));
                }
            else
                pp_st_f32(((u32)((((u32)(((u32)(object))) + (u32)((1828)) * 1u)))), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_800E5C9C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E5C9C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E5C9C = { "func_800E5C9C", 0x800E5C9Cu, "i", 'v', 32, pp_thunk_func_800E5C9C, 'g' };
