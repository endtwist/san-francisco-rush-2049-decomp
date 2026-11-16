/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guMtxIdent   (libultra guMtxIdent)
 *   ROM addr : 0x8000941C   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9de0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

static void pp_guMtxF2L(u32 mf, u32 m);
static void pp_guMtxIdentF(u32 mtx);
void pp_guMtxIdent(u32 mtx);

static /* guMtxF2L @ 0x800091E0: mechanically ported by port.py */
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

static /* guMtxIdentF @ 0x80009394: mechanically ported by port.py */
void pp_guMtxIdentF(u32 mtx)
{
    {
        s32 i;
        s32 j;
        f32 one = (f32)(0x1.0000000000000p+0f);
        f32 zero = (f32)(0x0.0p+0f);
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                for ((j = (s32)(0)); (j < 4); (j++))
                    {
                        if ((i == j))
                            {
                                pp_st_f32(((mtx + (u32)(i) * 16u) + (u32)(j) * 4u), one);
                            }
                        else
                            {
                                pp_st_f32(((mtx + (u32)(i) * 16u) + (u32)(j) * 4u), zero);
                            }
                    }
            }
    }
}

/* guMtxIdent @ 0x8000941C: mechanically ported by port.py */
void pp_guMtxIdent(u32 mtx)
{
    PP_FRAME(_fp, 64);
    {
        pp_guMtxIdentF((_fp + 0));
        pp_guMtxF2L((_fp + 0), ((u32)(mtx)));
    }
}

PPRet pp_thunk_guMtxIdent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxIdent((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxIdent = { "guMtxIdent", 0x8000941Cu, "i", 'v', 32, pp_thunk_guMtxIdent, 'g' };
