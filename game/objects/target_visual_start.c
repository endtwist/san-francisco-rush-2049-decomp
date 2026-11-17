/*
 * target_visual_start — starts the visual reaction of a target.
 *
 * Allocates an effect node running the type's callback (frame time 1/30), sets
 * the target state (+90) to 4 and clears flag bits 2 and 4. The car's velocity
 * is normalised into a matrix (PointInDir) which is copied into the target's
 * matrix at +20. The node is linked into 0x801391F0 and the hit sound plays.
 *
 * ROM: 0x8010E72C (252 bytes)  target_visual_start
 * ROM: none (C helper)  PointInDir
 */
#include "pp_rt.h"

static void pp_PointInDir(u32 dir, u32 m);
void pp_target_visual_start(u32 t);

static /* PointInDir @ 0x00000000 */
void pp_PointInDir(u32 dir, u32 m)
{
    {
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(dir), pp_ai(m + 0 /*MATRIX.uvs*/));
    }
}

/* target_visual_start @ 0x8010E72C */
void pp_target_visual_start(u32 t)
{
    PP_FRAME(_fp, 48);
    {
        u32 v;
        u32 car;
        if (!(v = pp_call_i(0x80090284u, "", "effect_node_alloc", 0)))
            {
                return;
            }
        pp_st_s16(v + 4 /*Visual.index*/, 0);
        pp_st_u32(v + 20 /*Visual.func*/, pp_ld_u32(0x80117530u + (u32)pp_ld_s16(t + 16 /*Target.type*/) * 48u + 12 /*TargInfo.visFunc*/));
        pp_st_u32(v + 12 /*Visual.data*/, t);
        pp_st_f32(v + 16 /*Visual.timeStamp*/, 0.0333333f);
        pp_st_s16(t + 90 /*Target.state*/, 4);
        pp_st_u8(t + 4 /*Target.flags*/, (u8)(pp_ld_u8(t + 4 /*Target.flags*/) & ~6));
        car = 0x80152818u + (u32)pp_ld_s8(t + 92 /*Target.slot*/) * 952u;
        pp_PointInDir(car + 20 /*GameCar.RWV*/, _fp + 0);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 0 + 0 /*MATRIX.uvs*/), pp_ai(t + 20 /*Target.uv*/));
        pp_st_u32(v + 0 /*Visual.next*/, pp_ld_u32(0x801391F0u));
        pp_st_u32(0x801391F0u, v);
        (s32)pp_call_i(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x80117530u + (u32)pp_ld_s16(t + 16 /*Target.type*/) * 48u + 28 /*TargInfo.sound*/)), pp_ai((u32)(s32)pp_ld_s8(t + 92 /*Target.slot*/)), pp_ai(t + 56 /*Target.soundPos*/), pp_ai(2));
    }
}

PPRet pp_thunk_target_visual_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_visual_start(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_target_visual_start = { "target_visual_start", 0x8010E72Cu, "i", 'v', 32, pp_thunk_target_visual_start, 'g' };
