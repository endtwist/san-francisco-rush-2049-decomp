/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010DBB8
 *   ROM addr : 0x8010DBB8   size: 324 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010DBB8.c (byte-matched; lock src/blob/func_8010DBB8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010DBB8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010DBB8(u32 t);

/* func_8010DBB8 @ 0x8010DBB8: mechanically ported by port.py */
void pp_func_8010DBB8(u32 t)
{
    {
        u32 v;
        u32 car;
        u32 info;
        f32 dot;
        (info = (u32)((0x80117530u + (u32)(pp_ld_s16((t + 16 /*Target.type*/))) * 48u)));
        pp_st_s16((t + 90 /*Target.state*/), ((s16)(7)));
        if ((!((v = (u32)(pp_call_i(0x80090284u, "", "func_80090284", 0))))))
            {
                return;
            }
        pp_st_s16((v + 4 /*Visual.index*/), ((s16)(0)));
        pp_st_u32((v + 20 /*Visual.func*/), pp_ld_u32((info + 12 /*TargInfo.visFunc*/)));
        pp_st_u32((v + 12 /*Visual.data*/), ((u32)(t)));
        pp_st_f32((v + 16 /*Visual.timeStamp*/), 0x1.1111000000000p-5f);
        (car = (u32)((0x80152818u + (u32)(pp_ld_s8((t + 92 /*Target.slot*/))) * 952u)));
        (dot = (f32)((((pp_ld_f32(((car + 20 /*GameCar.RWV*/) + (u32)(0) * 4u)) * pp_ld_f32(((t + 44 /*Target.dir*/) + (u32)(0) * 4u))) + (pp_ld_f32(((car + 20 /*GameCar.RWV*/) + (u32)(1) * 4u)) * pp_ld_f32(((t + 44 /*Target.dir*/) + (u32)(1) * 4u)))) + (pp_ld_f32(((car + 20 /*GameCar.RWV*/) + (u32)(2) * 4u)) * pp_ld_f32(((t + 44 /*Target.dir*/) + (u32)(2) * 4u))))));
        if ((dot > 0x0.0p+0f))
            {
                pp_call_v(0x80090E9Cu, "fi", "func_80090E9C", 2, pp_af(0x1.921fb60000000p+1f), pp_ai((u32)(((u32)((t + 20 /*Target.pos*/))))));
            }
        ({ u32 _t1 = (t + 4 /*Target.flags*/); pp_st_u8(_t1, (u8)((s32)pp_ld_u8(_t1) & (s32)((~6)))); });
        pp_st_u32((v + 0 /*Visual.next*/), pp_ld_u32(0x801391F0u));
        pp_st_u32(0x801391F0u, v);
        ((s32)pp_call_i(0x800FEA00u, "iiii", "stat_lap_split", 4, pp_ai((u32)(pp_ld_s32(((0x80117530u + (u32)(pp_ld_s16((t + 16 /*Target.type*/))) * 48u) + 28 /*TargInfo.sound*/)))), pp_ai((u32)(((s32)(pp_ld_s8((t + 92 /*Target.slot*/)))))), pp_ai((u32)((t + 56 /*Target.soundPos*/))), pp_ai((u32)(((u8)(2))))));
    }
}

PPRet pp_thunk_func_8010DBB8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010DBB8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010DBB8 = { "func_8010DBB8", 0x8010DBB8u, "i", 'v', 32, pp_thunk_func_8010DBB8, 'g' };
