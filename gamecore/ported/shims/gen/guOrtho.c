/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guOrtho   (libultra guOrtho)
 *   ROM addr : 0x80008BB4   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9660.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.1 (c17a3b7533) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

static void pp_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void pp_guOrtho(u32 m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);

static /* guOrthoF @ 0x80008A60: mechanically ported by port.py */
void pp_guOrthoF(u32 mf, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    {
        s32 i;
        s32 j;
        pp_call_v(0x80009394u, "i", "guMtxIdentF", 1, pp_ai((u32)(mf)));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(0) * 4u), (((f32)(2)) / ((r - l))));
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(1) * 4u), (((f32)(2)) / ((t - b))));
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(2) * 4u), (((f32)((-2))) / ((f - n))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(0) * 4u), ((-((r + l))) / ((r - l))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(1) * 4u), ((-((t + b))) / ((t - b))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(2) * 4u), ((-((f + n))) / ((f - n))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(3) * 4u), ((f32)(1)));
        for ((i = (s32)(0)); (i < 4); (i++))
            for ((j = (s32)(0)); (j < 4); (j++))
                ({ u32 _t1 = ((mf + (u32)(i) * 16u) + (u32)(j) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(scale))); });
    }
}

/* guOrtho @ 0x80008BB4: mechanically ported by port.py */
void pp_guOrtho(u32 m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    PP_FRAME(_fp, 64);
    {
        pp_guOrthoF((_fp + 0), l, r, b, t, n, f, scale);
        pp_call_v(0x800091E0u, "ii", "guMtxF2L", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(m)));
    }
}

PPRet pp_thunk_guOrtho(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guOrtho((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (f32)a[6].v.f, (f32)a[7].v.f);
    return r;
}
const PPPortInfo pp_info_guOrtho = { "guOrtho", 0x80008BB4u, "ifffffff", 'v', 32, pp_thunk_guOrtho, 'g' };
