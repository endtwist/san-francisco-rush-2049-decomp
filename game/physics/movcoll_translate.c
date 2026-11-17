/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : movcoll_translate
 *   ROM addr : 0x800C0294   size: 568 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800C0294.c (byte-matched; lock src/blob/func_800C0294.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/movcoll_translate.c (see docs/058). */
#include "pp_rt.h"

void pp_movcoll_translate(s32 id, u32 off);

/* movcoll_translate @ 0x800C0294: mechanically ported by port.py */
void pp_movcoll_translate(s32 id, u32 off)
{
    PP_FRAME(_fp, 32);
    {
        u32 r;
        u32 v;
        s32 n;
        u32 i;
        n = 0;
        r = pp_ld_u32(0x801525ECu);
        for (i = 0; i < pp_ld_u16(0x8015267Cu); i++, ({ u32 _o = r; r += 32u; _o; }))
            {
                if (id == pp_ld_u16(r + 0 /*.id*/))
                    {
                        n++;
                        v = pp_ld_u32(0x8015201Cu) + pp_ld_u16(r + 22 /*.vtx*/) * 8u;
                        pp_st_f32(_fp + 16 + 0 * 4u, (f32)((pp_ld_s16(v + 0 /*.pos*/ + 0 * 2u) << 5) + ((pp_ld_u16(v + 6 /*.frac*/) & 31744) >> 10)) * 0.03125f);
                        pp_st_f32(_fp + 16 + 1 * 4u, (f32)((pp_ld_s16(v + 0 /*.pos*/ + 1 * 2u) << 5) + ((pp_ld_u16(v + 6 /*.frac*/) & 992) >> 5)) * 0.03125f);
                        pp_st_f32(_fp + 16 + 2 * 4u, (f32)((pp_ld_s16(v + 0 /*.pos*/ + 2 * 2u) << 5) + (pp_ld_u16(v + 6 /*.frac*/) & 31)) * 0.03125f);
                        pp_st_f32(_fp + 16 + 0 * 4u, pp_ld_f32(_fp + 16 + 0 * 4u) + pp_ld_f32(off + 0 * 4u));
                        pp_st_f32(_fp + 16 + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + pp_ld_f32(off + 1 * 4u));
                        pp_st_f32(_fp + 16 + 2 * 4u, pp_ld_f32(_fp + 16 + 2 * 4u) + pp_ld_f32(off + 2 * 4u));
                        if (pp_ld_f32(_fp + 16 + 0 * 4u) * 32.0f < 0.0f)
                            {
                                pp_st_s32(_fp + 0 + 0 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 0 * 4u) * 32.0f - 0.5f));
                            }
                        else
                            {
                                pp_st_s32(_fp + 0 + 0 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 0 * 4u) * 32.0f + 0.5f));
                            }
                        if (pp_ld_f32(_fp + 16 + 1 * 4u) * 32.0f < 0.0f)
                            {
                                pp_st_s32(_fp + 0 + 1 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 1 * 4u) * 32.0f - 0.5f));
                            }
                        else
                            {
                                pp_st_s32(_fp + 0 + 1 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 1 * 4u) * 32.0f + 0.5f));
                            }
                        if (pp_ld_f32(_fp + 16 + 2 * 4u) * 32.0f < 0.0f)
                            {
                                pp_st_s32(_fp + 0 + 2 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 2 * 4u) * 32.0f - 0.5f));
                            }
                        else
                            {
                                pp_st_s32(_fp + 0 + 2 * 4u, pp_f2i_s32(pp_ld_f32(_fp + 16 + 2 * 4u) * 32.0f + 0.5f));
                            }
                        pp_st_s16(v + 0 /*.pos*/ + 0 * 2u, (s16)(pp_ld_s32(_fp + 0 + 0 * 4u) >> 5));
                        pp_st_s16(v + 0 /*.pos*/ + 1 * 2u, (s16)(pp_ld_s32(_fp + 0 + 1 * 4u) >> 5));
                        pp_st_s16(v + 0 /*.pos*/ + 2 * 2u, (s16)(pp_ld_s32(_fp + 0 + 2 * 4u) >> 5));
                        pp_st_u16(v + 6 /*.frac*/, (u16)(((pp_ld_s32(_fp + 0 + 0 * 4u) << 10) & 31744) | ((pp_ld_s32(_fp + 0 + 1 * 4u) << 5) & 992) | (pp_ld_s32(_fp + 0 + 2 * 4u) & 31)));
                    }
            }
        if (n == 0)
            {
                return;
            }
    }
}

PPRet pp_thunk_movcoll_translate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_translate((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_translate = { "movcoll_translate", 0x800C0294u, "ii", 'v', 32, pp_thunk_movcoll_translate, 'g' };
