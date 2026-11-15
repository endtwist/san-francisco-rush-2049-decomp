/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010E72C
 *   ROM addr : 0x8010E72C   size: 252 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010E72C.c (byte-matched; lock src/blob/func_8010E72C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010E72C.c (see docs/058). */
#include "pp_rt.h"

static void pp_PointInDir(u32 dir, u32 m);
void pp_func_8010E72C(u32 t);

static /* PointInDir @ 0x00000000: mechanically ported by port.py */
void pp_PointInDir(u32 dir, u32 m)
{
    {
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)(dir)), pp_ai((u32)((m + 0 /*MATRIX.uvs*/))));
    }
}

/* func_8010E72C @ 0x8010E72C: mechanically ported by port.py */
void pp_func_8010E72C(u32 t)
{
    PP_FRAME(_fp, 48);
    {
        u32 v;
        u32 car;
        if ((!((v = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0))))))
            {
                return;
            }
        pp_st_s16((v + 4 /*Visual.index*/), ((s16)(0)));
        pp_st_u32((v + 20 /*Visual.func*/), pp_ld_u32(((0x80117530u + (u32)(pp_ld_s16((t + 16 /*Target.type*/))) * 48u) + 12 /*TargInfo.visFunc*/)));
        pp_st_u32((v + 12 /*Visual.data*/), ((u32)(t)));
        pp_st_f32((v + 16 /*Visual.timeStamp*/), 0x1.1111000000000p-5f);
        pp_st_s16((t + 90 /*Target.state*/), ((s16)(4)));
        ({ u32 _t1 = (t + 4 /*Target.flags*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) & (s32)((~6)))); });
        (car = (u32)((0x80152818u + (u32)(pp_ld_s8((t + 92 /*Target.slot*/))) * 952u)));
        pp_PointInDir((car + 20 /*GameCar.RWV*/), (_fp + 0));
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((_fp + 0) + 0 /*MATRIX.uvs*/))), pp_ai((u32)((t + 20 /*Target.uv*/))));
        pp_st_u32((v + 0 /*Visual.next*/), pp_ld_u32(0x801391F0u));
        pp_st_u32(0x801391F0u, v);
        ((s32)pp_call_i(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((0x80117530u + (u32)(pp_ld_s16((t + 16 /*Target.type*/))) * 48u) + 28 /*TargInfo.sound*/)))), pp_ai((u32)(((s32)(pp_ld_s8((t + 92 /*Target.slot*/)))))), pp_ai((u32)((t + 56 /*Target.soundPos*/))), pp_ai((u32)(((u8)(2))))));
    }
}

PPRet pp_thunk_func_8010E72C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010E72C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010E72C = { "func_8010E72C", 0x8010E72Cu, "i", 'v', 32, pp_thunk_func_8010E72C, 'g' };
