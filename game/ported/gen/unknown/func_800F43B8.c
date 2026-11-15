/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F43B8
 *   ROM addr : 0x800F43B8   size: 576 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F43B8.c (byte-matched; lock src/blob/func_800F43B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F43B8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F43B8(void);

/* func_800F43B8 @ 0x800F43B8: mechanically ported by port.py */
void pp_func_800F43B8(void)
{
    {
        s32 i;
        s32 idx;
        u32 rec;
        if ((pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/)) == ((u32)(0))))
            {
                pp_st_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/), (0x80146150u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 1 /*.index*/))) * 4u));
            }
        (idx = (s32)(((s32)(pp_ld_s8((pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/))) + 44 /*.data*/)) + 0 /*.base*/)) + 1788 /*.unk6FC*/))))));
        for ((i = (s32)(0)); (i < 2); (i++))
            {
                if ((i == 0))
                    {
                        (rec = (u32)(((pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/))) + 44 /*.data*/)) + 0 /*.base*/)) + 1668 /*.recs*/) + (u32)(idx) * 28u)));
                    }
                else
                    {
                        (rec = (u32)((0x80151618u + (u32)(idx) * 28u)));
                    }
                ({ u32 _t1 = (rec + 4 /*.total*/); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
                if ((((s32)(pp_ld_u8((0x80154450u + 1 /*.unk1*/)))) == 0))
                    {
                        ({ u32 _t2 = ((rec + 6 /*.count*/) + (u32)(0) * 2u); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                    }
                else
                    if ((((s32)(pp_ld_u8((0x80154450u + 1 /*.unk1*/)))) == 1))
                        {
                            ({ u32 _t3 = ((rec + 6 /*.count*/) + (u32)(1) * 2u); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                        }
                    else
                        if ((((s32)(pp_ld_u8((0x80154450u + 1 /*.unk1*/)))) == 2))
                            {
                                ({ u32 _t4 = ((rec + 6 /*.count*/) + (u32)(2) * 2u); u16 _o = pp_ld_u16(_t4); u16 _n = (u16)(_o + 1); pp_st_u16(_t4, _n); _o; });
                            }
                if (pp_ld_s8(0x80142760u))
                    {
                        ({ u32 _t5 = (rec + 12 /*.unkC*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                        if ((((s32)(pp_ld_u8((0x80154450u + 1 /*.unk1*/)))) < 3))
                            {
                                ({ u32 _t6 = (rec + 14 /*.unkE*/); u16 _o = pp_ld_u16(_t6); u16 _n = (u16)(_o + 1); pp_st_u16(_t6, _n); _o; });
                            }
                    }
                ({ u32 _t7 = (rec + 24 /*.sum*/); pp_st_s32(_t7, (s32)((s32)pp_ld_s32(_t7) + (s32)(((s32)(pp_ld_u16((0x80154450u + 2 /*.unk2*/))))))); });
                if ((((s32)(pp_ld_u16((rec + 16 /*.best*/)))) < ((s32)(pp_ld_u16((0x80154450u + 2 /*.unk2*/))))))
                    {
                        pp_st_u16((rec + 16 /*.best*/), pp_ld_u16((0x80154450u + 2 /*.unk2*/)));
                    }
                if (((pp_ld_f32((rec + 20 /*.bestTime*/)) == 0x0.0p+0f) || (pp_ld_f32((pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/))) + 44 /*.data*/)) + 0 /*.base*/)) + 1796 /*.unk704*/)) < pp_ld_f32((rec + 20 /*.bestTime*/)))))
                    {
                        pp_st_f32((rec + 20 /*.bestTime*/), pp_ld_f32((pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/))) + 44 /*.data*/)) + 0 /*.base*/)) + 1796 /*.unk704*/)));
                    }
            }
        pp_call_v(0x800CD6E0u, "ii", "menu_dialog_close", 2, pp_ai((u32)(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/)))), pp_ai((u32)(((u8)(pp_ld_s8((pp_ld_u32((pp_ld_u32((pp_ld_u32(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*.ref*/))) + 44 /*.data*/)) + 0 /*.base*/)) + 1788 /*.unk6FC*/)))))));
    }
}

PPRet pp_thunk_func_800F43B8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F43B8();
    return r;
}
const PPPortInfo pp_info_func_800F43B8 = { "func_800F43B8", 0x800F43B8u, "", 'v', 32, pp_thunk_func_800F43B8, 'g' };
