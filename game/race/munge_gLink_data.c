/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : munge_gLink_data
 *   ROM addr : 0x800EC914   size: 596 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EC914.c (byte-matched; lock src/blob/func_800EC914.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/munge_gLink_data.c (see docs/058). */
#include "pp_rt.h"

void pp_munge_gLink_data(void);

/* munge_gLink_data @ 0x800EC914: mechanically ported by port.py */
void pp_munge_gLink_data(void)
{
    {
        s32 i;
        s32 index;
        s32 j;
        u32 m;
        u32 gc;
        pp_st_s8(0x80152744u, 0);
        for (i = 0; i < pp_ld_s16(0x801543CAu); i++)
            {
                m = 0x8014A250u + (u32)i * 2056u;
                gc = 0x80152818u + (u32)i * 952u;
                pp_st_s16(m + 1994 /*.we_control*/, (s16)(pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*.owner*/) == 0));
                pp_st_s8(m + 1996 /*.drone_type*/, 0);
                pp_st_s16(m + 1992 /*.in_game*/, (s16)((pp_ld_u8(0x80153E88u + (u32)i * 8u + 6 /*.flags*/) & 128) != 0));
                if (pp_ld_s16(m + 1992 /*.in_game*/))
                    {
                        pp_st_s16(0x8014A250u + (u32)({ u32 _t1 = 0x80152744u; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; }) * 2056u + 1990 /*.slot*/, (s16)i);
                        pp_st_s8(gc + 859 /*.place*/, (s8)i);
                        pp_st_u8(gc + 238 /*.unkEE*/, pp_ld_u8(0x80153E88u + (u32)i * 8u + 5 /*.unk5*/));
                        pp_st_s8(m + 1996 /*.drone_type*/, (s8)(pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*.owner*/) < 6 ? 1 : 2));
                    }
            }
        for (i = pp_ld_s16(0x801543CAu); i < 6; i++)
            {
                m = 0x8014A250u + (u32)i * 2056u;
                pp_st_s16(m + 1994 /*.we_control*/, (s16)(pp_ld_u8(0x80153E88u + (u32)i * 8u + 7 /*.owner*/) == 0));
                pp_st_s8(m + 1996 /*.drone_type*/, 0);
                pp_st_s16(m + 1992 /*.in_game*/, 0);
            }
        pp_st_s16(0x8015274Cu, 0);
        j = pp_ld_s16(0x8015274Cu);
        pp_st_s16(0x80152768u, (s16)j);
        pp_st_s16(0x80153FD2u, (s16)j);
        for (i = 0; i < pp_ld_s8(0x80152744u); i++)
            {
                index = pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*.slot*/);
                if (pp_ld_s8(0x8014A250u + (u32)index * 2056u + 1996 /*.drone_type*/) == 2)
                    {
                        j = pp_ld_s16(0x80153FD2u);
                        pp_st_s16(0x80143A40u + (u32)j * 2u, (s16)index);
                        pp_st_s16(0x80153FD2u, (s16)(j + 1));
                    }
                else
                    {
                        j = pp_ld_s16(0x80152768u);
                        pp_st_s16(0x801527D8u + (u32)j * 2u, (s16)index);
                        pp_st_s16(0x80152768u, (s16)(j + 1));
                        if (pp_ld_s16(0x8014A250u + (u32)index * 2056u + 1994 /*.we_control*/))
                            {
                                pp_st_s16(0x80152808u + (u32)({ u32 _t2 = 0x8015274Cu; s16 _o = pp_ld_s16(_t2); s16 _n = (s16)(_o + 1); pp_st_s16(_t2, _n); _o; }) * 2u, (s16)index);
                            }
                    }
            }
        pp_st_s32(0x80143FF4u, 0);
    }
}

PPRet pp_thunk_munge_gLink_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_munge_gLink_data();
    return r;
}
const PPPortInfo pp_info_munge_gLink_data = { "munge_gLink_data", 0x800EC914u, "", 'v', 32, pp_thunk_munge_gLink_data, 'g' };
