/*
 * munge_gLink_data — builds the active car lists from the slot table.
 *
 * Reads the slot table at 0x80153E88 and builds the active car list from each
 * slot's control, drone type, in-game flag, model slot and place, then the human,
 * drone and own-drone lists. The field order matches the arcade munge_gLink_data.
 *
 * ROM: 0x800EC914 (596 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_munge_gLink_data(void);

void pp_munge_gLink_data(void)
{
    {
        s32 i;
        s32 index;
        s32 j;
        u32 m;
        u32 gc;
        ST(g_num_cars, 0);
        for (i = 0; i < pp_ld_s16(0x801543CAu); i++)
            {
                m = 0x8014A250u + (u32)i * 2056u;
                gc = 0x80152818u + (u32)i * 952u;
                pp_st_s16(m + 1994 /*.we_control*/, (s16)(LD(slots, i, kind) == 0));
                pp_st_s8(m + 1996 /*.drone_type*/, 0);
                pp_st_s16(m + 1992 /*.in_game*/, (s16)((pp_ld_u8(0x80153E88u + (u32)i * 8u + 6 /*.flags*/) & 128) != 0));
                if (pp_ld_s16(m + 1992 /*.in_game*/))
                    {
                        ST(cars, ({ u32 _t1 = 0x80152744u; s8 _o = pp_ld_s8(_t1); s8 _n = (s8)(_o + 1); pp_st_s8(_t1, _n); _o; }), slot, (s16)i);
                        pp_st_s8(gc + 859 /*.place*/, (s8)i);
                        pp_st_u8(gc + 238 /*.unkEE*/, LD(slots, i, selection));
                        pp_st_s8(m + 1996 /*.drone_type*/, (s8)(LD(slots, i, kind) < 6 ? 1 : 2));
                    }
            }
        for (i = pp_ld_s16(0x801543CAu); i < 6; i++)
            {
                m = 0x8014A250u + (u32)i * 2056u;
                pp_st_s16(m + 1994 /*.we_control*/, (s16)(LD(slots, i, kind) == 0));
                pp_st_s8(m + 1996 /*.drone_type*/, 0);
                pp_st_s16(m + 1992 /*.in_game*/, 0);
            }
        ST(ai_count, 0);
        j = LD(ai_count);
        pp_st_s16(0x80152768u, (s16)j);
        pp_st_s16(0x80153FD2u, (s16)j);
        for (i = 0; i < LD(g_num_cars); i++)
            {
                index = LD(cars, i, slot);
                if (LD(cars, index, kind) == 2)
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
                        if (LD(cars, index, s7CA))
                            {
                                ST(ai_list, ({ u32 _t2 = 0x8015274Cu; s16 _o = pp_ld_s16(_t2); s16 _n = (s16)(_o + 1); pp_st_s16(_t2, _n); _o; }), car_index, (s16)index);
                            }
                    }
            }
        ST(g_framecount, 0);
    }
}

PPRet pp_thunk_munge_gLink_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_munge_gLink_data();
    return r;
}
const PPPortInfo pp_info_munge_gLink_data = { "munge_gLink_data", 0x800EC914u, "", 'v', 32, pp_thunk_munge_gLink_data, 'g' };
