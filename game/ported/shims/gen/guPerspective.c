/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guPerspective   (libultra guPerspective)
 *   ROM addr : 0x80008E50   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9820.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

static void pp_guPerspectiveF(u32 mf, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void pp_guPerspective(u32 m, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);

static /* guPerspectiveF @ 0x80008C20: mechanically ported by port.py */
void pp_guPerspectiveF(u32 mf, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    {
        f32 cot;
        s32 i;
        s32 j;
        pp_call_v(0x80009394u, "i", "guMtxIdentF", 1, pp_ai((u32)(mf)));
        (fovy = (f32)((f64)fovy * (f64)(pp_ld_f64(0x8002D7F0u))));
        (cot = (f32)((pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af((fovy / ((f32)(2))))) / pp_call_f(0x80008730u, "f", "sinf", 1, pp_af((fovy / ((f32)(2))))))));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(0) * 4u), (cot / aspect));
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(1) * 4u), cot);
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(2) * 4u), (((near + far)) / ((near - far))));
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(3) * 4u), ((f32)((-1))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(2) * 4u), ((((((f32)(2)) * near) * far)) / ((near - far))));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(3) * 4u), ((f32)(0)));
        for ((i = (s32)(0)); (i < 4); (i++))
            for ((j = (s32)(0)); (j < 4); (j++))
                ({ u32 _t1 = ((mf + (u32)(i) * 16u) + (u32)(j) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(scale))); });
        if ((perspNorm != ((u32)((((u32)(0)))))))
            {
                if ((((f64)((near + far))) <= 0x1.0000000000000p+1))
                    {
                        pp_st_u16(perspNorm, ((u16)(65535)));
                    }
                else
                    {
                        pp_st_u16(perspNorm, pp_f2i_u16(((((0x1.0000000000000p+1 * 0x1.0000000000000p+16)) / ((f64)(((near + far))))))));
                        if ((((s32)(pp_ld_u16(perspNorm))) <= 0))
                            pp_st_u16(perspNorm, ((u16)(1)));
                    }
            }
    }
}

/* guPerspective @ 0x80008E50: mechanically ported by port.py */
void pp_guPerspective(u32 m, u32 perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    PP_FRAME(_fp, 64);
    {
        pp_guPerspectiveF((_fp + 0), perspNorm, fovy, aspect, near, far, scale);
        pp_call_v(0x800091E0u, "ii", "guMtxF2L", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(m)));
    }
}

PPRet pp_thunk_guPerspective(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guPerspective((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (f32)a[6].v.f);
    return r;
}
const PPPortInfo pp_info_guPerspective = { "guPerspective", 0x80008E50u, "iifffff", 'v', 32, pp_thunk_guPerspective, 'g' };
