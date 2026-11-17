/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DE860
 *   ROM addr : 0x800DE860   size: 844 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DE860.c (byte-matched; lock src/blob/func_800DE860.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/ai/func_800DE860.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800DE860(void);

/* func_800DE860 @ 0x800DE860: mechanically ported by port.py */
void pp_func_800DE860(void)
{
    {
        s16 i;
        s16 best;
        s32 j;
        f32 s;
        f32 d;
        f32 bd;
        f32 k1;
        f32 k2;
        if ((pp_ld_s16(0x8014A108u) == 1 && pp_ld_s8(0x80152030u) < 5) || pp_ld_s8(0x80150F14u) == 0)
            {
                for (j = 0; j < 6; j++)
                    {
                        if (pp_ld_u8(0x80153E88u + (u32)j * 8u + 7 /*.flag*/) == 0 || pp_ld_u8(0x80153E88u + (u32)j * 8u + 7 /*.flag*/) == 6)
                            {
                                pp_st_f32(0x8014A250u + (u32)j * 2056u + 1024 /*.scale*/, 1.0f);
                            }
                    }
            }
        else
            {
                best = -1;
                for (i = 0; i < 6; i++)
                    {
                        if (pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1992 /*.active*/) != 0 && pp_ld_s8(0x80152818u + (u32)i * 952u + 857 /*.state*/) < 2 && (pp_ld_s8(0x8014A250u + (u32)i * 2056u + 1996 /*.kind*/) == 2 || pp_ld_s8(0x80152030u) == 5))
                            {
                                if (best == -1)
                                    {
                                        best = i;
                                    }
                                else
                                    if (pp_ld_f32(0x80152818u + (u32)best * 952u + 256 /*.dist*/) < pp_ld_f32(0x80152818u + (u32)i * 952u + 256 /*.dist*/))
                                        {
                                            best = i;
                                        }
                            }
                    }
                k1 = 0.1f;
                k2 = 1.5e3f;
                bd = pp_ld_f32(0x80152818u + (u32)best * 952u + 256 /*.dist*/);
                for (i = 0; i < 6; i++)
                    {
                        if (pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1992 /*.active*/) != 0 && pp_ld_s8(0x80152818u + (u32)i * 952u + 857 /*.state*/) < 2 && (pp_ld_s8(0x8014A250u + (u32)i * 2056u + 1996 /*.kind*/) == 2 || pp_ld_s8(0x80152030u) == 5))
                            {
                                d = bd - pp_ld_f32(0x80152818u + (u32)i * 952u + 256 /*.dist*/);
                                if (d > k2)
                                    {
                                        s = k1 + 1.0f;
                                    }
                                else
                                    {
                                        s = (d * k1) / k2 + (f32)1;
                                    }
                                if (pp_ld_s8(0x80150F14u) == 1)
                                    {
                                        s = ((f32)1 - s) * 0.5f + (f32)1;
                                    }
                                pp_st_f32(0x8014A250u + (u32)i * 2056u + 1024 /*.scale*/, pp_ld_f32(0x8014A250u + (u32)i * 2056u + 1024 /*.scale*/) * 0.97f + 0.03f * s);
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800DE860(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DE860();
    return r;
}
const PPPortInfo pp_info_func_800DE860 = { "func_800DE860", 0x800DE860u, "", 'v', 32, pp_thunk_func_800DE860, 'g' };
