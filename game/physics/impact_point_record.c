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
 * ROM: 0x800DED78 (488 bytes)
 */
#include "pp_rt.h"

void pp_impact_point_record(s32 player, s16 index, u32 vec, f32 threshold);


void pp_impact_point_record(s32 player, s16 index, u32 vec, f32 threshold)
{
    {
        f32 force;
        if (pp_ld_s32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 20 /*Impact24.flag*/) == 0)
            {
                if (pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/) && pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 0 /*Impact24.force*/) == (f32)0)
                    {
                        if (pp_ld_f32(vec + 0 * 4u) == (f32)0 && pp_ld_f32(vec + 1 * 4u) == (f32)0 && pp_ld_f32(vec + 2 * 4u) == (f32)0)
                            {
                                if (pp_ld_f32(0x8002EB90u) - pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/) > 0.5f)
                                    pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/, (f32)0);
                            }
                        else
                            pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/, pp_ld_f32(0x8002EB90u));
                    }
                else
                    {
                        if (pp_ld_f32(vec + 0 * 4u) != (f32)0 || pp_ld_f32(vec + 1 * 4u) != (f32)0 || pp_ld_f32(vec + 2 * 4u) != (f32)0)
                            {
                                force = sqrtf((pp_ld_f32(vec + 0 * 4u) * pp_ld_f32(vec + 0 * 4u) + pp_ld_f32(vec + 1 * 4u) * pp_ld_f32(vec + 1 * 4u)) + pp_ld_f32(vec + 2 * 4u) * pp_ld_f32(vec + 2 * 4u));
                                if (threshold < force)
                                    {
                                        if (force > pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 0 /*Impact24.force*/))
                                            {
                                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 0 /*Impact24.force*/, force);
                                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 4 /*Impact24.vector*/ + 0 * 4u, pp_ld_f32(vec + 0 * 4u));
                                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 4 /*Impact24.vector*/ + 1 * 4u, pp_ld_f32(vec + 1 * 4u));
                                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 4 /*Impact24.vector*/ + 2 * 4u, pp_ld_f32(vec + 2 * 4u));
                                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/, pp_ld_f32(0x8002EB90u));
                                            }
                                    }
                            }
                        if (pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/) && pp_ld_f32(0x8002EB90u) - pp_ld_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/) > pp_ld_f32(0x80124320u))
                            {
                                pp_st_s32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 20 /*Impact24.flag*/, 1);
                                pp_st_f32(0x80140808u + (u32)player * 120u + 0 /*Impact120.point*/ + (u32)index * 24u + 16 /*Impact24.timestamp*/, pp_ld_f32(0x8002EB90u));
                            }
                    }
            }
    }
}

PPRet pp_thunk_impact_point_record(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_impact_point_record((s32)a[0].v.i, (s16)a[1].v.i, a[2].v.i, a[3].v.f);
    return r;
}
const PPPortInfo pp_info_impact_point_record = { "impact_point_record", 0x800DED78u, "iiif", 'v', 32, pp_thunk_impact_point_record, 'o' };
