/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : crowd_cheer_play
 *   ROM addr : 0x800B39BC   size: 400 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/crowd_cheer_play.c (byte-matched; lock src/blob/crowd_cheer_play.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/crowd_cheer_play.c (see docs/058). */
#include "pp_rt.h"

void pp_crowd_cheer_play(u32 group, s32 x1, s32 y1, s32 x2, s32 y2);

/* crowd_cheer_play @ 0x800B39BC: mechanically ported by port.py */
void pp_crowd_cheer_play(u32 group, s32 x1, s32 y1, s32 x2, s32 y2)
{
    {
        s32 i;
        if ((x2 < x1))
            {
                (x1 = (s32)((s32)x1 ^ (s32)(x2)));
                (x2 = (s32)((s32)x2 ^ (s32)(x1)));
                (x1 = (s32)((s32)x1 ^ (s32)(x2)));
            }
        if ((y2 < y1))
            {
                (y1 = (s32)((s32)y1 ^ (s32)(y2)));
                (y2 = (s32)((s32)y2 ^ (s32)(y1)));
                (y1 = (s32)((s32)y1 ^ (s32)(y2)));
            }
        for ((i = (s32)(0)); (i < 5); (i++))
            {
                pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 14 /*.x*/), ((s16)(x1)));
                pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 16 /*.y*/), ((s16)(y1)));
                pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 20 /*.width*/), ((s16)((x2 - x1))));
                pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 22 /*.height*/), ((s16)((y2 - y1))));
            }
        pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(0) * 4u)) + 22 /*.height*/), ((s16)(1)));
        pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(1) * 4u)) + 20 /*.width*/), ((s16)(1)));
        ({ u32 _t1 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(1) * 4u)) + 16 /*.y*/); s16 _o = pp_ld_s16(_t1); s16 _n = (s16)(_o + 1); pp_st_s16(_t1, _n); _o; });
        ({ u32 _t2 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(1) * 4u)) + 22 /*.height*/); pp_st_s16(_t2, (s16)((s32)pp_ld_s16(_t2) - (s32)(2))); });
        ({ u32 _t3 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(2) * 4u)) + 14 /*.x*/); s16 _o = pp_ld_s16(_t3); s16 _n = (s16)(_o + 1); pp_st_s16(_t3, _n); _o; });
        ({ u32 _t4 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(2) * 4u)) + 16 /*.y*/); s16 _o = pp_ld_s16(_t4); s16 _n = (s16)(_o + 1); pp_st_s16(_t4, _n); _o; });
        ({ u32 _t5 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(2) * 4u)) + 20 /*.width*/); pp_st_s16(_t5, (s16)((s32)pp_ld_s16(_t5) - (s32)(2))); });
        ({ u32 _t6 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(2) * 4u)) + 22 /*.height*/); pp_st_s16(_t6, (s16)((s32)pp_ld_s16(_t6) - (s32)(2))); });
        ({ u32 _t7 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 14 /*.x*/); pp_st_s16(_t7, (s16)((s32)pp_ld_s16(_t7) + (s32)((((s32)(pp_ld_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 20 /*.width*/)))) - 1)))); });
        pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 20 /*.width*/), ((s16)(1)));
        ({ u32 _t8 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 16 /*.y*/); s16 _o = pp_ld_s16(_t8); s16 _n = (s16)(_o + 1); pp_st_s16(_t8, _n); _o; });
        ({ u32 _t9 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 22 /*.height*/); pp_st_s16(_t9, (s16)((s32)pp_ld_s16(_t9) - (s32)(2))); });
        ({ u32 _t10 = (pp_ld_u32(((group + 12 /*.part*/) + (u32)(4) * 4u)) + 16 /*.y*/); pp_st_s16(_t10, (s16)((s32)pp_ld_s16(_t10) + (s32)((((s32)(pp_ld_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(4) * 4u)) + 22 /*.height*/)))) - 1)))); });
        pp_st_s16((pp_ld_u32(((group + 12 /*.part*/) + (u32)(4) * 4u)) + 22 /*.height*/), ((s16)(1)));
        for ((i = (s32)(0)); (i < 5); (i++))
            {
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)))));
            }
    }
}

PPRet pp_thunk_crowd_cheer_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_crowd_cheer_play((u32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_crowd_cheer_play = { "crowd_cheer_play", 0x800B39BCu, "iiiii", 'v', 32, pp_thunk_crowd_cheer_play, 'g' };
