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
 * Native: the positions are typed three-float vectors (the thunk hands the caller's: a heap record's field or a frame cell); the
 * vector and the scratch result are locals with pseudo addresses for the two callees.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

s32 pp_pos_pull_toward_target_if_blocked(f32 *pos, const f32 *target);

s32 pp_pos_pull_toward_target_if_blocked(f32 *pos, const f32 *target)
{
    f32 vec[3];
    u8 scratch[48] = { 0 };
    u32 vec_addr = nat_local_addr(vec, sizeof vec);
    u32 scratch_addr = nat_local_addr(scratch, sizeof scratch);
    u32 hit = (u32)pp_call_i(0x800ADD58u, "iiiiii", "world_raycast", 6, pp_ai(nat_map_n64(target)), pp_ai(nat_map_n64(pos)),
                             pp_ai(scratch_addr), pp_ai(0x3F000000u), pp_ai(1), pp_ai(6));

    if (hit != 0) {
        vec[0] = target[0] - pos[0];
        vec[1] = target[1] - pos[1];
        vec[2] = target[2] - pos[2];
        vec3_normalize(vec_addr);
        pos[0] = vec[0] * 0.25f + pos[0];
        pos[1] = vec[1] * 0.25f + pos[1];
        pos[2] = vec[2] * 0.25f + pos[2];
    }
    nat_local_release(scratch);
    nat_local_release(vec);
    return 0;
}

PPRet pp_thunk_pos_pull_toward_target_if_blocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pos_pull_toward_target_if_blocked((f32 *)nat_ptr(a[0].v.i), (const f32 *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_pos_pull_toward_target_if_blocked = { "pos_pull_toward_target_if_blocked", 0x800C69C0u, "ii", 'i', 32, pp_thunk_pos_pull_toward_target_if_blocked, 'g' };
