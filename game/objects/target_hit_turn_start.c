/*
 * target_hit_turn_start — starts the turn reaction of a hit target.
 *
 * Sets the target state (+90) to 7 and allocates an effect node that runs the
 * type's visual callback (table entry at 0x80117530 + type * 48, +12) with a
 * frame time of 1/30. If the hitting car's velocity points along the target's
 * direction the target matrix is turned half a circle about y. Clears flag
 * bits 2 and 4, links the node into the active list 0x801391F0 and plays the
 * type's hit sound.
 *
 * ROM: 0x8010DBB8 (324 bytes)
 */
#include "pp_rt.h"

void pp_target_hit_turn_start(u32 t);

/* target_hit_turn_start @ 0x8010DBB8 */
void pp_target_hit_turn_start(u32 t)
{
    {
        u32 v;
        u32 car;
        u32 info;
        f32 dot;
        info = 0x80117530u + (u32)pp_ld_s16(t + 16 /*Target.type*/) * 48u;
        pp_st_s16(t + 90 /*Target.state*/, 7);
        if (!(v = pp_call_i(0x80090284u, "", "effect_node_alloc", 0)))
            {
                return;
            }
        pp_st_s16(v + 4 /*Visual.index*/, 0);
        pp_st_u32(v + 20 /*Visual.func*/, pp_ld_u32(info + 12 /*TargInfo.visFunc*/));
        pp_st_u32(v + 12 /*Visual.data*/, t);
        pp_st_f32(v + 16 /*Visual.timeStamp*/, 0.0333333f);
        car = 0x80152818u + (u32)pp_ld_s8(t + 92 /*Target.slot*/) * 952u;
        dot = (pp_ld_f32(car + 20 /*GameCar.RWV*/ + 0 * 4u) * pp_ld_f32(t + 44 /*Target.dir*/ + 0 * 4u) + pp_ld_f32(car + 20 /*GameCar.RWV*/ + 1 * 4u) * pp_ld_f32(t + 44 /*Target.dir*/ + 1 * 4u)) + pp_ld_f32(car + 20 /*GameCar.RWV*/ + 2 * 4u) * pp_ld_f32(t + 44 /*Target.dir*/ + 2 * 4u);
        if (dot > 0.0f)
            {
                pp_call_v(0x80090E9Cu, "fi", "mat3_rotate_y", 2, pp_af(3.1415927f), pp_ai(t + 20 /*Target.pos*/));
            }
        pp_st_u8(t + 4 /*Target.flags*/, (u8)(pp_ld_u8(t + 4 /*Target.flags*/) & ~6));
        pp_st_u32(v + 0 /*Visual.next*/, pp_ld_u32(0x801391F0u));
        pp_st_u32(0x801391F0u, v);
        (s32)pp_call_i(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x80117530u + (u32)pp_ld_s16(t + 16 /*Target.type*/) * 48u + 28 /*TargInfo.sound*/)), pp_ai((u32)(s32)pp_ld_s8(t + 92 /*Target.slot*/)), pp_ai(t + 56 /*Target.soundPos*/), pp_ai(2));
    }
}

PPRet pp_thunk_target_hit_turn_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_hit_turn_start(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_target_hit_turn_start = { "target_hit_turn_start", 0x8010DBB8u, "i", 'v', 32, pp_thunk_target_hit_turn_start, 'g' };
