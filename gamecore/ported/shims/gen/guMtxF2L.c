/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guMtxF2L   (libultra guMtxF2L (callee of guOrtho/guPerspective))
 *   ROM addr : 0x800091E0   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9de0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.1 (c17a3b7533) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

void pp_guMtxF2L(u32 mf, u32 m);

/* guMtxF2L @ 0x800091E0: mechanically ported by port.py */
void pp_guMtxF2L(u32 mf, u32 m)
{
    {
        s32 i;
        s32 j;
        s32 e1;
        s32 e2;
        u32 ai;
        u32 af;
        (ai = (u32)(((u32)(((m + (u32)(0) * 16u) + (u32)(0) * 4u)))));
        (af = (u32)(((u32)(((m + (u32)(2) * 16u) + (u32)(0) * 4u)))));
        for ((i = (s32)(0)); (i < 4); (i++))
            for ((j = (s32)(0)); (j < 2); (j++))
                {
                    (e1 = (s32)(((s32)((pp_f2i_s32(((pp_ld_f32(((mf + (u32)(i) * 16u) + (u32)((j * 2)) * 4u)) * ((f32)(65536))))))))));
                    (e2 = (s32)(((s32)((pp_f2i_s32(((pp_ld_f32(((mf + (u32)(i) * 16u) + (u32)(((j * 2) + 1)) * 4u)) * ((f32)(65536))))))))));
                    pp_st_s32((({ u32 _o = ai; ai += 4u; _o; })), ((s32)((((((u32)(e1)) & 4294901760u)) | ((u32)(((((e2 >> 16)) & 65535))))))));
                    pp_st_s32((({ u32 _o = af; af += 4u; _o; })), ((s32)((((((u32)(((e1 << 16)))) & 4294901760u)) | ((u32)(((e2 & 65535))))))));
                }
    }
}

PPRet pp_thunk_guMtxF2L(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxF2L((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxF2L = { "guMtxF2L", 0x800091E0u, "ii", 'v', 32, pp_thunk_guMtxF2L, 'g' };
