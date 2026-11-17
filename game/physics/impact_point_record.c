/* game/physics/impact_point_record.c — HAND override (wave-2 ui).
 *   ROM addr : 0x800DED78   size: 488 bytes
 *   started from: SFRush2049-decomp/cloud/work/frontier/dot_audio_force_20261005/candidate.c : impact_point_record (provisional, port.py slice)
 *   why: candidate swaps player/index (ROM: a0*120 + (s16)a1*24) and takes the threshold from the o32 stack; the ROM reads it from f18 (IPA register parameter)
 * Fixed by hand against the ROM disassembly (tools/port2/ui/mipsdis.py impact_point_record);
 * validated by the oracle (game/tests/oracle_ui/test.sh). */
#include "pp_rt.h"

void pp_impact_point_record(s32 player, s16 index, u32 vec, f32 threshold);

/* impact_point_record @ 0x800DED78: mechanically ported by port.py */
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
