/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : ambient_sound_set
 *   ROM addr : 0x800B3B4C   size: 448 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/ambient_sound_set.c (byte-matched; lock src/blob/ambient_sound_set.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/ambient_sound_set.c (see docs/058). */
#include "pp_rt.h"

u32 pp_ambient_sound_set(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);

/* ambient_sound_set @ 0x800B3B4C: mechanically ported by port.py */
u32 pp_ambient_sound_set(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own)
{
    {
        u32 group = (u32)(0x80116DE4u);
        s32 i;
        for ((i = (s32)(0)); (i < 16); ((i++), ({ u32 _o = group; group += 32u; _o; })))
            {
                if ((!pp_ld_s8((group + 0 /*.active*/))))
                    break;
            }
        if ((i >= 16))
            return group;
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
        pp_st_u8((group + 2 /*.a*/), ((u8)(0)));
        pp_st_u8((group + 3 /*.b*/), ((u8)(0)));
        pp_st_u8((group + 4 /*.c*/), ((u8)(16)));
        pp_st_u8((group + 5 /*.d*/), ((u8)(style)));
        pp_st_u8((group + 6 /*.e*/), ((u8)(0)));
        pp_st_u8((group + 7 /*.f*/), ((u8)(0)));
        pp_st_u8((group + 8 /*.g*/), ((u8)(192)));
        pp_st_u8((group + 9 /*.h*/), ((u8)(style)));
        pp_st_u8((group + 1 /*.own*/), ((u8)(own)));
        pp_st_s8((group + 0 /*.active*/), ((s8)(1)));
        for ((i = (s32)(0)); (i < 5); (i++))
            {
                pp_st_u32(((group + 12 /*.part*/) + (u32)(i) * 4u), pp_call_i(0x800B3704u, "iiii", "func_800B3704", 4, pp_ai((u32)(((u32)(0)))), pp_ai((u32)(x1)), pp_ai((u32)(y1)), pp_ai((u32)(0))));
                pp_st_u8((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 24 /*.status*/), ((u8)(style)));
                pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 4 /*.bytes4*/), (group + 2 /*.a*/));
                pp_st_s32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 40 /*.word40*/), word40);
                pp_st_s32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 44 /*.word44*/), word44);
                pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(i) * 4u)) + 48 /*.link48*/), ((u32)(0)));
            }
        pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(0) * 4u)) + 48 /*.link48*/), ((u32)(group)));
        pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(0) * 4u)) + 4 /*.bytes4*/), (group + 6 /*.e*/));
        pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(1) * 4u)) + 4 /*.bytes4*/), (group + 6 /*.e*/));
        pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(3) * 4u)) + 4 /*.bytes4*/), (group + 6 /*.e*/));
        pp_st_u32((pp_ld_u32(((group + 12 /*.part*/) + (u32)(4) * 4u)) + 4 /*.bytes4*/), (group + 6 /*.e*/));
        pp_call_v(0x800B39BCu, "iiiii", "crowd_cheer_play", 5, pp_ai((u32)(group)), pp_ai((u32)(x1)), pp_ai((u32)(y1)), pp_ai((u32)(x2)), pp_ai((u32)(y2)));
        return group;
    }
}

PPRet pp_thunk_ambient_sound_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_ambient_sound_set((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i, (s32)a[7].v.i);
    return r;
}
const PPPortInfo pp_info_ambient_sound_set = { "ambient_sound_set", 0x800B3B4Cu, "iiiiiiii", 'i', 32, pp_thunk_ambient_sound_set, 'g' };
