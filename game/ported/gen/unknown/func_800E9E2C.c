/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E9E2C
 *   ROM addr : 0x800E9E2C   size: 732 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E9E2C.c (byte-matched; lock src/blob/func_800E9E2C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E9E2C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E9E2C(u32 object, u32 carpos, u32 matrix);

/* func_800E9E2C @ 0x800E9E2C: mechanically ported by port.py */
void pp_func_800E9E2C(u32 object, u32 carpos, u32 matrix)
{
    PP_FRAME(_fp, 16);
    {
        f32 ang;
        s32 slot = (s32)(((s32)(pp_ld_s8((object + 860 /*.slot*/)))));
        if (((((s32)(pp_ld_s8((0x80110680u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 1u)))) == 1) && ((pp_ld_f32((0x80110668u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 4u)) + 0x1.4000000000000p+3f) < pp_ld_f32(0x801543CCu))))
            {
                pp_st_f32((0x80110668u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 4u), pp_ld_f32(0x801543CCu));
                pp_st_s8((0x80110680u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 1u), ((s8)(2)));
            }
        if ((((s32)(pp_ld_s8((0x80110680u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 1u)))) == 2))
            (ang = (f32)(((((f32)((pp_rem_u32((pp_f2i_u32(((pp_ld_f32((0x80110668u + (u32)(pp_ld_s8((object + 859 /*.car*/))) * 4u)) * 0x1.f400000000000p+9f)))), ((u32)(6000)))))) * ((0x1.0000000000000p+0f / ((f32)(6000))))) * 0x1.921fb60000000p+2f)));
        else
            (ang = (f32)(((((f32)((pp_rem_u32((pp_f2i_u32(((pp_ld_f32(0x801543CCu) * 0x1.f400000000000p+9f)))), ((u32)(6000)))))) * ((0x1.0000000000000p+0f / ((f32)(6000))))) * 0x1.921fb60000000p+2f)));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(ang)) * 0x1.e000000000000p+3f));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), 0x1.4000000000000p+3f);
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(ang)) * 0x1.e000000000000p+3f));
        pp_st_f32((0x80152720u + (u32)(slot) * 4u), 0x0.0p+0f);
        pp_call_v(0x800E8D50u, "iiii", "func_800E8D50", 4, pp_ai((u32)(object)), pp_ai((u32)(carpos)), pp_ai((u32)(matrix)), pp_ai((u32)((_fp + 0))));
    }
}

PPRet pp_thunk_func_800E9E2C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E9E2C((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E9E2C = { "func_800E9E2C", 0x800E9E2Cu, "iii", 'v', 32, pp_thunk_func_800E9E2C, 'g' };
