/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800F45F8
 *   ROM addr : 0x800F45F8   size: 900 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B80/func_800F45F8_native.c:func_800F45F8 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800F45F8.c. */
#include "pp_rt.h"

void pp_func_800F45F8(u32 values, f32 time);

/* func_800F45F8 @ 0x800F45F8: mechanically ported by port.py */
void pp_func_800F45F8(u32 values, f32 time)
{
    {
        u32 session;
        s32 count;
        s32 i;
        s32 j;
        s32 bit;
        s32 best;
        s32 first;
        s32 second;
        s32 difference;
        (session = (u32)(((u32)((((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*Player76.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(1780) * 1u))))));
        (count = (s32)((6 - (((((s32)(pp_ld_s16(0x8014A108u))) == 1) ? 0 : 2)))));
        if ((((s32)(pp_ld_u8(0x801543D4u))) > 0))
            {
                ({ u32 _t1 = (values + (u32)(0) * 1u); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) ^ (s32)(((s32)(pp_ld_u8((values + (u32)(1) * 1u))))))); });
                ({ u32 _t2 = (values + (u32)(1) * 1u); pp_st_u8(_t2, (u8)((s32)pp_ld_u8(_t2) ^ (s32)(((s32)(pp_ld_u8((values + (u32)(0) * 1u))))))); });
                ({ u32 _t3 = (values + (u32)(0) * 1u); pp_st_u8(_t3, (u8)((s32)pp_ld_u8(_t3) ^ (s32)(((s32)(pp_ld_u8((values + (u32)(1) * 1u))))))); });
            }
        for ((i = (s32)(0)); (i < count); (i++))
            {
                (bit = (s32)((((s32)(pp_ld_s8(0x80154628u))) * 3)));
                for ((j = (s32)(0)); (j < 3); (j++))
                    {
                        pp_st_u8(((session + 20 /*Session76.packed*/) + (u32)(((i * 9) + ((bit >> 3)))) * 1u), ((u8)((((((s32)(pp_ld_u8(((session + 20 /*Session76.packed*/) + (u32)(((i * 9) + ((bit >> 3)))) * 1u)))) & (~((1 << ((bit & 7))))))) | ((((((s32)(pp_ld_u8((values + (u32)(i) * 1u)))) & 1)) << ((bit & 7))))))));
                        ({ u32 _t4 = (values + (u32)(i) * 1u); pp_st_u8(_t4, (u8)((s32)pp_ld_u8(_t4) >> (1))); });
                        (bit++);
                    }
            }
        ({ u32 _t5 = (session + 16 /*Session76.score*/); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(time))); });
        ({ u32 _t6 = (session + 9 /*Session76.length*/); s8 _o = pp_ld_s8(_t6); s8 _n = (s8)(_o + 1); pp_st_s8(_t6, _n); _o; });
        pp_call_v(0x800F34D8u, "", "net_session_update", 0);
        ({ u32 _t7 = 0x80154628u; s8 _o = pp_ld_s8(_t7); s8 _n = (s8)(_o - 1); pp_st_s8(_t7, _n); _o; });
        if ((((s32)(pp_ld_s8((session + 9 /*Session76.length*/)))) >= ((s32)(pp_ld_s8(0x80154640u)))))
            pp_call_v(0x800F43B8u, "", "func_800F43B8", 0);
        if ((((s32)(pp_ld_s8((session + 8 /*Session76.mode*/)))) == 3))
            {
                if ((((s32)(pp_ld_s16(0x8014A108u))) == 1))
                    (best = (s32)(((s32)(pp_ld_u8(((0x80154450u + (u32)(0) * 76u) + 1 /*Ranking76.place*/))))));
                else
                    (best = (s32)(((((s32)(pp_ld_u8(((0x80154450u + (u32)(0) * 76u) + 1 /*Ranking76.place*/)))) < ((s32)(pp_ld_u8(((0x80154450u + (u32)(1) * 76u) + 1 /*Ranking76.place*/))))) ? ((s32)(pp_ld_u8(((0x80154450u + (u32)(0) * 76u) + 1 /*Ranking76.place*/)))) : ((s32)(pp_ld_u8(((0x80154450u + (u32)(1) * 76u) + 1 /*Ranking76.place*/)))))));
                for ((i = (s32)(0)); (i < 6); (i++))
                    {
                        if ((((s32)(pp_ld_u8(((0x80154450u + (u32)(i) * 76u) + 1 /*Ranking76.place*/)))) == 0))
                            (first = (s32)(i));
                        else
                            if ((((s32)(pp_ld_u8(((0x80154450u + (u32)(i) * 76u) + 1 /*Ranking76.place*/)))) == 1))
                                (second = (s32)(i));
                    }
                (difference = (s32)((((s32)(pp_ld_u16(((0x80154450u + (u32)(first) * 76u) + 2 /*Ranking76.score*/)))) - ((s32)(pp_ld_u16(((0x80154450u + (u32)(second) * 76u) + 2 /*Ranking76.score*/)))))));
                if (((((((((best == 0) && (((s32)(pp_ld_u8((session + 7 /*Session76.level*/)))) < 5)) && (difference >= 20))) || ((((best == 0) && (((s32)(pp_ld_u8((session + 7 /*Session76.level*/)))) < 4)) && (difference >= 6)))) || (((best < 2) && (((s32)(pp_ld_u8((session + 7 /*Session76.level*/)))) < 3)))) || (((best < 3) && (((s32)(pp_ld_u8((session + 7 /*Session76.level*/)))) < 2)))) || (((best < 4) && (((s32)(pp_ld_u8((session + 7 /*Session76.level*/)))) <= 0)))))
                    ({ u32 _t8 = (session + 7 /*Session76.level*/); u8 _o = pp_ld_u8(_t8); u8 _n = (u8)(_o + 1); pp_st_u8(_t8, _n); _o; });
            }
        pp_call_v(0x800CD748u, "i", "object_data_allocate", 1, pp_ai((u32)(pp_ld_u32(((0x8014A118u + (u32)(pp_ld_u8(0x801543D4u)) * 76u) + 72 /*Player76.handle*/)))));
    }
}

PPRet pp_thunk_func_800F45F8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F45F8((u32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_800F45F8 = { "func_800F45F8", 0x800F45F8u, "if", 'v', 32, pp_thunk_func_800F45F8, 'g' };
