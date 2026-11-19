/*
 * impact_point_record — tracks the strongest impact at one contact point.
 *
 * Each player has five 24-byte points at 0x80140808 + player * 120 (force,
 * vector, timestamp at +16, flag at +20), updated from a force vector and
 * a threshold. A flagged point is left alone. A point holding a timestamp
 * but no force just follows the input: a non-zero vector refreshes the
 * timestamp, a zero one for over half a second clears it. Otherwise a
 * vector whose length exceeds both the threshold and the stored force
 * replaces the force, vector and timestamp; a point whose timestamp is
 * older than a constant gets its flag set and the timestamp refreshed.
 * Times come from timer_sec (0x8002EB90).
 *
 * Native: the points are impact_points[player * 5 + point] (ImpactPoint, spec), the force vector is three consecutive
 * floats of a car (BODYFORCE_n_* or lastforce_*: passed as a pointer to the first), the age limit is k_impact.point_age_limit.
 *
 * ROM: 0x800DED78 (488 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void impact_point_record(s32 player, s16 index, const f32 *vec, f32 threshold);

/* impact_point_record @ 0x800DED78 */
void impact_point_record(s32 player, s16 index, const f32 *vec, f32 threshold)
{
    ImpactPoint *pt = &impact_points[NAT_IDX(player, 4) * 5 + NAT_IDX(index, 5)];
    f32 force;

    if (pt->flag != 0)
        return;
    if (pt->timestamp != 0.0f && pt->force == 0.0f) {
        if (vec[0] == 0.0f && vec[1] == 0.0f && vec[2] == 0.0f) {
            if (timer_sec - pt->timestamp > 0.5f)
                pt->timestamp = 0.0f;
        } else {
            pt->timestamp = timer_sec;
        }
    } else {
        if (vec[0] != 0.0f || vec[1] != 0.0f || vec[2] != 0.0f) {
            force = sqrtf((vec[0] * vec[0] + vec[1] * vec[1]) + vec[2] * vec[2]);
            if (threshold < force) {
                if (force > pt->force) {
                    pt->force = force;
                    pt->vector[0] = vec[0];
                    pt->vector[1] = vec[1];
                    pt->vector[2] = vec[2];
                    pt->timestamp = timer_sec;
                }
            }
        }
        if (pt->timestamp != 0.0f && timer_sec - pt->timestamp > k_impact.point_age_limit) {
            pt->flag = 1;
            pt->timestamp = timer_sec;
        }
    }
}

PPRet pp_thunk_impact_point_record(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    impact_point_record((s32)a[0].v.i, (s16)a[1].v.i, (const f32 *)nat_map_host(a[2].v.i), a[3].v.f);
    return r;
}
const PPPortInfo pp_info_impact_point_record = { "impact_point_record", 0x800DED78u, "iiif", 'v', 32, pp_thunk_impact_point_record, 'o' };
