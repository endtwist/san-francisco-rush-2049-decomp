/*
 * pos_pull_toward_target_if_blocked — nudges a position a quarter of the way toward a target when a ray between them hits.
 *
 * Casts world_raycast from target to pos with range 0.5 (passed as raw bits
 * 0x3F000000 in $a3), mask 1 and flags 6, using a scratch result. When it
 * reports a hit, the vector from pos to target is normalised with
 * vec3_normalize (which may rewrite it) and pos moves by a quarter of that
 * vector. Always returns 0.
 *
 * ROM: 0x800C69C0 (224 bytes)
 */
#include "pp_rt.h"

s32 pp_pos_pull_toward_target_if_blocked(u32 pos, u32 target);

/* pos_pull_toward_target_if_blocked @ 0x800C69C0 */
s32 pp_pos_pull_toward_target_if_blocked(u32 pos, u32 target)
{
    PP_FRAME(_fp, 0x40);
    const u32 vec = _fp + 0, scratch = _fp + 0x10;
    u32 hit = pp_call_i(0x800ADD58u, "iiiiii", "world_raycast", 6, pp_ai(target), pp_ai(pos), pp_ai(scratch),
                        pp_ai(0x3F000000u), pp_ai(1), pp_ai(6));
    if (hit != 0) {
        pp_st_f32(vec + 0, pp_ld_f32(target + 0) - pp_ld_f32(pos + 0));
        pp_st_f32(vec + 4, pp_ld_f32(target + 4) - pp_ld_f32(pos + 4));
        pp_st_f32(vec + 8, pp_ld_f32(target + 8) - pp_ld_f32(pos + 8));
        pp_call_v(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(vec));
        f32 py = pp_ld_f32(pos + 4);
        pp_st_f32(pos + 0, pp_ld_f32(vec + 0) * 0.25f + pp_ld_f32(pos + 0));
        f32 pz = pp_ld_f32(pos + 8);
        pp_st_f32(pos + 4, pp_ld_f32(vec + 4) * 0.25f + py);
        pp_st_f32(pos + 8, pp_ld_f32(vec + 8) * 0.25f + pz);
    }
    return 0;
}

PPRet pp_thunk_pos_pull_toward_target_if_blocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pos_pull_toward_target_if_blocked(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pos_pull_toward_target_if_blocked = { "pos_pull_toward_target_if_blocked", 0x800C69C0u, "ii", 'i', 32, pp_thunk_pos_pull_toward_target_if_blocked, 'o' };
