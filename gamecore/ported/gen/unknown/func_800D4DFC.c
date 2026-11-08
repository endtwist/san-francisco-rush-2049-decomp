/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D4DFC
 *   ROM addr : 0x800D4DFC   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D4DFC.c (byte-matched; lock src/blob/func_800D4DFC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D4DFC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D4DFC(u32 object);

/* func_800D4DFC @ 0x800D4DFC: mechanically ported by port.py */
void pp_func_800D4DFC(u32 object)
{
    {
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)((object + 748 /*ModelSnapshot.uv*/))), pp_ai((u32)((object + 1952 /*ModelSnapshot.reckon_uv*/))));
        pp_st_s16((object + 1880 /*ModelSnapshot.speed_scaled*/), ((s16)(pp_f2i_s32((((((((pp_ld_f32((object + 1348 /*ModelSnapshot.rear3_radius*/)) * pp_ld_f32((object + 1420 /*ModelSnapshot.rear3_angvel*/))) + (pp_ld_f32((object + 1328 /*ModelSnapshot.rear2_angvel*/)) * pp_ld_f32((object + 1256 /*ModelSnapshot.rear2_radius*/))))) * 0x1.0000000000000p-1f)) * 0x1.5d17460000000p+1f))))));
        {
            s32 i;
            for ((i = (s32)(0)); (i < 4); (i++))
                {
                    pp_st_f32(((object + 1884 /*ModelSnapshot.reckon_suscomp*/) + (u32)(i) * 4u), pp_ld_f32(((object + 1484 /*ModelSnapshot.suscomp*/) + (u32)(i) * 4u)));
                    pp_st_f32(((object + 1900 /*ModelSnapshot.reckon_airdist*/) + (u32)(i) * 4u), pp_ld_f32(((object + 1516 /*ModelSnapshot.airdist*/) + (u32)(i) * 4u)));
                }
        }
        {
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(0) * 4u)) + (u32)(0) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(0) * 4u)) + (u32)(0) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(0) * 4u)) + (u32)(1) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(0) * 4u)) + (u32)(1) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(0) * 4u)) + (u32)(2) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(0) * 4u)) + (u32)(2) * 4u)));
        }
        ;
        {
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(3) * 4u)) + (u32)(0) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(3) * 4u)) + (u32)(0) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(3) * 4u)) + (u32)(1) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(3) * 4u)) + (u32)(1) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(3) * 4u)) + (u32)(2) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(3) * 4u)) + (u32)(2) * 4u)));
        }
        ;
        {
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(6) * 4u)) + (u32)(0) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(6) * 4u)) + (u32)(0) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(6) * 4u)) + (u32)(1) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(6) * 4u)) + (u32)(1) * 4u)));
            pp_st_f32(((((object + 1916 /*ModelSnapshot.reckon_vectors*/) + (u32)(6) * 4u)) + (u32)(2) * 4u), pp_ld_f32(((((object + 1844 /*ModelSnapshot.base_vectors*/) + (u32)(6) * 4u)) + (u32)(2) * 4u)));
        }
        ;
    }
}

PPRet pp_thunk_func_800D4DFC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D4DFC((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D4DFC = { "func_800D4DFC", 0x800D4DFCu, "i", 'v', 32, pp_thunk_func_800D4DFC, 'g' };
