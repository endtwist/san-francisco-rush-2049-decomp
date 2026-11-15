/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E8D50
 *   ROM addr : 0x800E8D50   size: 448 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E8D50.c (byte-matched; lock src/blob/func_800E8D50.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E8D50.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E8D50(u32 object, u32 carpos, u32 matrix, u32 res);

/* func_800E8D50 @ 0x800E8D50: mechanically ported by port.py */
void pp_func_800E8D50(u32 object, u32 carpos, u32 matrix, u32 res)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 slot = (s32)(((s32)(pp_ld_s8((object + 860 /*.slot*/)))));
        if (matrix)
            pp_call_v(0x800E8CB8u, "iii", "func_800E8CB8", 3, pp_ai((u32)(((u32)(object)))), pp_ai((u32)(((u32)(carpos)))), pp_ai((u32)(((u32)(matrix)))));
        if ((((s32)(pp_ld_s16(((0x8014A914u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 2056u) + 0 /*.status*/)))) >= 0))
            {
                pp_st_f32((0x80152708u + (u32)(slot) * 4u), 0x0.0p+0f);
            }
        else
            {
                pp_st_f32((0x80152708u + (u32)(slot) * 4u), (pp_ld_f32((0x80152720u + (u32)(slot) * 4u)) * 0x1.3333340000000p-1f));
                if ((pp_ld_s32(0x8002EB98u) == 3))
                    ({ u32 _t1 = (0x80152708u + (u32)(slot) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(0x1.8000000000000p-1f))); });
                else
                    if ((pp_ld_s32(0x8002EB98u) == 4))
                        ({ u32 _t2 = (0x80152708u + (u32)(slot) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(0x1.3333340000000p-1f))); });
                    else
                        if ((pp_ld_s32(0x8002EB98u) == 5))
                            ({ u32 _t3 = (0x80152708u + (u32)(slot) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(0x1.0000000000000p-1f))); });
            }
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*.position*/) + (u32)(i) * 4u), (((pp_ld_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*.position*/) + (u32)(i) * 4u)) * pp_ld_f32((0x80152708u + (u32)(slot) * 4u))) + (((pp_ld_f32((carpos + (u32)(i) * 4u)) + pp_ld_f32((res + (u32)(i) * 4u)))) * ((0x1.0000000000000p+0f - pp_ld_f32((0x80152708u + (u32)(slot) * 4u))))))));
                pp_st_f32(((_fp + 0) + (u32)(i) * 4u), (pp_ld_f32((carpos + (u32)(i) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*.position*/) + (u32)(i) * 4u))));
            }
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((0x80150B70u + (u32)(slot) * 152u) + 96 /*.matrix*/))));
    }
}

PPRet pp_thunk_func_800E8D50(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E8D50((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E8D50 = { "func_800E8D50", 0x800E8D50u, "iiii", 'v', 32, pp_thunk_func_800E8D50, 'g' };
