/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C0294
 *   ROM addr : 0x800C0294   size: 568 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800C0294.c (byte-matched; lock src/blob/func_800C0294.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C0294.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C0294(s32 id, u32 off);

/* func_800C0294 @ 0x800C0294: mechanically ported by port.py */
void pp_func_800C0294(s32 id, u32 off)
{
    PP_FRAME(_fp, 32);
    {
        u32 r;
        u32 v;
        s32 n;
        u32 i;
        (n = (s32)(0));
        (r = (u32)(pp_ld_u32(0x801525ECu)));
        for ((i = (u32)(((u32)(0)))); (i < ((u32)(pp_ld_u16(0x8015267Cu)))); ((i++), ({ u32 _o = r; r += 32u; _o; })))
            {
                if ((id == ((s32)(pp_ld_u16((r + 0 /*.id*/))))))
                    {
                        (n++);
                        (v = (u32)((pp_ld_u32(0x8015201Cu) + (u32)(pp_ld_u16((r + 22 /*.vtx*/))) * 8u)));
                        pp_st_f32(((_fp + 16) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16(((v + 0 /*.pos*/) + (u32)(0) * 2u)))) << 5)) + ((((((s32)(pp_ld_u16((v + 6 /*.frac*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 16) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16(((v + 0 /*.pos*/) + (u32)(1) * 2u)))) << 5)) + ((((((s32)(pp_ld_u16((v + 6 /*.frac*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 16) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16(((v + 0 /*.pos*/) + (u32)(2) * 2u)))) << 5)) + ((((s32)(pp_ld_u16((v + 6 /*.frac*/)))) & 31)))))) * 0x1.0000000000000p-5f));
                        pp_st_f32(((_fp + 16) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(0) * 4u)) + pp_ld_f32((off + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 16) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) + pp_ld_f32((off + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 16) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 16) + (u32)(2) * 4u)) + pp_ld_f32((off + (u32)(2) * 4u))));
                        if (((pp_ld_f32(((_fp + 16) + (u32)(0) * 4u)) * 0x1.0000000000000p+5f) < 0x0.0p+0f))
                            {
                                pp_st_s32(((_fp + 0) + (u32)(0) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(0) * 4u)) * 0x1.0000000000000p+5f) - 0x1.0000000000000p-1f)));
                            }
                        else
                            {
                                pp_st_s32(((_fp + 0) + (u32)(0) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(0) * 4u)) * 0x1.0000000000000p+5f) + 0x1.0000000000000p-1f)));
                            }
                        if (((pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) * 0x1.0000000000000p+5f) < 0x0.0p+0f))
                            {
                                pp_st_s32(((_fp + 0) + (u32)(1) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) * 0x1.0000000000000p+5f) - 0x1.0000000000000p-1f)));
                            }
                        else
                            {
                                pp_st_s32(((_fp + 0) + (u32)(1) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(1) * 4u)) * 0x1.0000000000000p+5f) + 0x1.0000000000000p-1f)));
                            }
                        if (((pp_ld_f32(((_fp + 16) + (u32)(2) * 4u)) * 0x1.0000000000000p+5f) < 0x0.0p+0f))
                            {
                                pp_st_s32(((_fp + 0) + (u32)(2) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(2) * 4u)) * 0x1.0000000000000p+5f) - 0x1.0000000000000p-1f)));
                            }
                        else
                            {
                                pp_st_s32(((_fp + 0) + (u32)(2) * 4u), pp_f2i_s32(((pp_ld_f32(((_fp + 16) + (u32)(2) * 4u)) * 0x1.0000000000000p+5f) + 0x1.0000000000000p-1f)));
                            }
                        pp_st_s16(((v + 0 /*.pos*/) + (u32)(0) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(0) * 4u)) >> 5))));
                        pp_st_s16(((v + 0 /*.pos*/) + (u32)(1) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(1) * 4u)) >> 5))));
                        pp_st_s16(((v + 0 /*.pos*/) + (u32)(2) * 2u), ((s16)((pp_ld_s32(((_fp + 0) + (u32)(2) * 4u)) >> 5))));
                        pp_st_u16((v + 6 /*.frac*/), ((u16)(((((((pp_ld_s32(((_fp + 0) + (u32)(0) * 4u)) << 10)) & 31744)) | ((((pp_ld_s32(((_fp + 0) + (u32)(1) * 4u)) << 5)) & 992))) | ((pp_ld_s32(((_fp + 0) + (u32)(2) * 4u)) & 31))))));
                    }
            }
        if ((n == 0))
            {
                return;
            }
    }
}

PPRet pp_thunk_func_800C0294(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C0294((s32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C0294 = { "func_800C0294", 0x800C0294u, "ii", 'v', 32, pp_thunk_func_800C0294, 'g' };
