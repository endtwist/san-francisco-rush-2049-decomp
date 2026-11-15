/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guLookAtF   (libultra guLookAtF)
 *   ROM addr : 0x80008EB0   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9ab0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

void pp_guLookAtF(u32 mf, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

/* guLookAtF @ 0x80008EB0: mechanically ported by port.py */
void pp_guLookAtF(u32 mf, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
    {
        f32 len;
        f32 xLook;
        f32 yLook;
        f32 zLook;
        f32 xRight;
        f32 yRight;
        f32 zRight;
        pp_call_v(0x80009394u, "i", "guMtxIdentF", 1, pp_ai((u32)(mf)));
        (xLook = (f32)((xAt - xEye)));
        (yLook = (f32)((yAt - yEye)));
        (zLook = (f32)((zAt - zEye)));
        (len = (f32)(((f32)(((-0x1.0000000000000p+0) / ((f64)(sqrtf((((xLook * xLook) + (yLook * yLook)) + (zLook * zLook))))))))));
        (xLook = (f32)((f32)xLook * (f32)(len)));
        (yLook = (f32)((f32)yLook * (f32)(len)));
        (zLook = (f32)((f32)zLook * (f32)(len)));
        (xRight = (f32)(((yUp * zLook) - (zUp * yLook))));
        (yRight = (f32)(((zUp * xLook) - (xUp * zLook))));
        (zRight = (f32)(((xUp * yLook) - (yUp * xLook))));
        (len = (f32)(((f32)((0x1.0000000000000p+0 / ((f64)(sqrtf((((xRight * xRight) + (yRight * yRight)) + (zRight * zRight))))))))));
        (xRight = (f32)((f32)xRight * (f32)(len)));
        (yRight = (f32)((f32)yRight * (f32)(len)));
        (zRight = (f32)((f32)zRight * (f32)(len)));
        (xUp = (f32)(((yLook * zRight) - (zLook * yRight))));
        (yUp = (f32)(((zLook * xRight) - (xLook * zRight))));
        (zUp = (f32)(((xLook * yRight) - (yLook * xRight))));
        (len = (f32)(((f32)((0x1.0000000000000p+0 / ((f64)(sqrtf((((xUp * xUp) + (yUp * yUp)) + (zUp * zUp))))))))));
        (xUp = (f32)((f32)xUp * (f32)(len)));
        (yUp = (f32)((f32)yUp * (f32)(len)));
        (zUp = (f32)((f32)zUp * (f32)(len)));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(0) * 4u), xRight);
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(0) * 4u), yRight);
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(0) * 4u), zRight);
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(0) * 4u), (-((((xEye * xRight) + (yEye * yRight)) + (zEye * zRight)))));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(1) * 4u), xUp);
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(1) * 4u), yUp);
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(1) * 4u), zUp);
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(1) * 4u), (-((((xEye * xUp) + (yEye * yUp)) + (zEye * zUp)))));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(2) * 4u), xLook);
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(2) * 4u), yLook);
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(2) * 4u), zLook);
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(2) * 4u), (-((((xEye * xLook) + (yEye * yLook)) + (zEye * zLook)))));
        pp_st_f32(((mf + (u32)(0) * 16u) + (u32)(3) * 4u), ((f32)(0)));
        pp_st_f32(((mf + (u32)(1) * 16u) + (u32)(3) * 4u), ((f32)(0)));
        pp_st_f32(((mf + (u32)(2) * 16u) + (u32)(3) * 4u), ((f32)(0)));
        pp_st_f32(((mf + (u32)(3) * 16u) + (u32)(3) * 4u), ((f32)(1)));
    }
}

PPRet pp_thunk_guLookAtF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guLookAtF((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (f32)a[6].v.f, (f32)a[7].v.f, (f32)a[8].v.f, (f32)a[9].v.f);
    return r;
}
const PPPortInfo pp_info_guLookAtF = { "guLookAtF", 0x80008EB0u, "ifffffffff", 'v', 32, pp_thunk_guLookAtF, 'g' };
