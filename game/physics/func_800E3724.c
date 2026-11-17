/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E3724
 *   ROM addr : 0x800E3724   size: 600 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_sym_controls/group.c (byte-matched; lock src/blob/groups/frontier_sym_controls/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800E3724.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800E3430(u32 m);
void pp_func_800E3724(u32 m);

static /* func_800E3430 @ 0x800E3430: mechanically ported by port.py */
void pp_func_800E3430(u32 m)
{
    {
        f32 rolloff;
        s32 i;
        u32 td;
        u32 gc = 0x80152818u + (u32)pp_ld_s16(m + 1990 /*MODELDAT.net_node*/) * 952u;
        pp_st_f32(m + 1588 /*MODELDAT.dt*/, pp_ld_f32(m + 1816 /*MODELDAT.in_modeltime*/));
        pp_st_f32(m + 1592 /*MODELDAT.idt*/, (f32)1 / pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(m + 944 /*MODELDAT.steerangle*/, pp_ld_f32(m + 964 /*MODELDAT.steergain*/) * pp_ld_f32(m + 1824 /*MODELDAT.in_wheel*/));
        pp_st_f32(m + 972 /*MODELDAT.clutch*/, pp_ld_f32(m + 1828 /*MODELDAT.in_clutch*/));
        if (pp_ld_s8(gc + 239 /*CAR_DATA.place_locked*/) == 1)
            {
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
            }
        else
            {
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, pp_ld_f32(m + 1836 /*MODELDAT.in_throttle*/));
            }
        if (pp_ld_s8(0x80152718u) || pp_ld_s8(gc + 239 /*CAR_DATA.place_locked*/))
            {
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 0.7f);
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
                pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
            }
        else
            if (pp_ld_s8(0x8013FECBu))
                {
                    pp_st_f32(m + 980 /*MODELDAT.brake*/, 0.33f);
                    pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
                    pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
                }
            else
                {
                    pp_st_f32(m + 980 /*MODELDAT.brake*/, pp_ld_f32(m + 1832 /*MODELDAT.in_brake*/));
                }
        if (pp_ld_f32(m + 980 /*MODELDAT.brake*/) > 0.99f)
            {
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 1.0f);
            }
        if (!pp_ld_s8(m + 10 /*MODELDAT.autotrans*/))
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, pp_st_s16(m + 1012 /*MODELDAT.gear*/, pp_ld_s8(m + 1840 /*MODELDAT.in_gear*/)));
            }
        else
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, pp_ld_s8(m + 1840 /*MODELDAT.in_gear*/));
            }
        if (pp_ld_s32(m + 1808 /*MODELDAT.flags*/) < 0)
            {
                pp_st_s16(m + 1014 /*MODELDAT.commandgear*/, 0);
                pp_st_s16(m + 1012 /*MODELDAT.gear*/, 0);
                pp_st_f32(m + 972 /*MODELDAT.clutch*/, 1.0f);
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 1.0f);
            }
        for (i = 0, td = m + 1072 /*MODELDAT.tires*/ + 0 * 92u; i < 4; ++i, ({ u32 _o = td; td += 92u; td; }))
            {
                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > 0.0f)
                    {
                        if (pp_ld_f32(td + 72 /*tiredes.angvel*/) < 1.0e1f)
                            {
                                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) < 2.0f)
                                    {
                                        rolloff = 0.0f;
                                    }
                                else
                                    {
                                        rolloff = pp_ld_f32(td + 72 /*tiredes.angvel*/) * 0.05f;
                                    }
                            }
                        else
                            {
                                rolloff = 1.0f;
                            }
                    }
                else
                    {
                        if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > -1.0e1f)
                            {
                                if (pp_ld_f32(td + 72 /*tiredes.angvel*/) > -2.0f)
                                    {
                                        rolloff = 0.0f;
                                    }
                                else
                                    {
                                        rolloff = pp_ld_f32(td + 72 /*tiredes.angvel*/) * 0.05f;
                                    }
                            }
                        else
                            {
                                rolloff = -1.0f;
                            }
                    }
                pp_st_f32(m + 948 /*MODELDAT.torque*/ + (u32)i * 4u, (-pp_ld_f32(m + 988 /*MODELDAT.brakegain*/ + (u32)i * 4u) * pp_ld_f32(m + 980 /*MODELDAT.brake*/)) * rolloff);
            }
    }
}

/* func_800E3724 @ 0x800E3724: mechanically ported by port.py */
void pp_func_800E3724(u32 m)
{
    {
        s32 absvel;
        s32 i;
        s32 j;
        pp_func_800E3430(m);
        if (pp_ld_s8(m + 1600 /*MODELDAT.crashflag*/) || pp_ld_s8(0x80152818u + (u32)pp_ld_s16(m + 1990 /*MODELDAT.net_node*/) * 952u + 857 /*CAR_DATA.unk359*/))
            {
                pp_st_f32(m + 944 /*MODELDAT.steerangle*/, 0.0f);
                pp_st_f32(m + 972 /*MODELDAT.clutch*/, 0.0f);
                pp_st_f32(m + 980 /*MODELDAT.brake*/, 0.0f);
                pp_st_f32(m + 976 /*MODELDAT.throttle*/, 0.0f);
            }
        pp_call_v(0x800E32CCu, "i", "func_800E32CC", 1, pp_ai(m));
        pp_call_v(0x800E2A64u, "i", "object_update_full", 1, pp_ai(m));
        pp_call_v(0x800E0B20u, "i", "func_800E0B20", 1, pp_ai(m));
        pp_st_s16(m + 2000 /*MODELDAT.rpm*/, pp_f2i_s16((pp_ld_f32(m + 1032 /*MODELDAT.engangvel*/) * 9.549305f) * 0.9f));
        if (pp_ld_s8(m + 10 /*MODELDAT.autotrans*/) == 0 && pp_ld_f32(m + 976 /*MODELDAT.throttle*/) > 0.5f && (pp_ld_s16(m + 2000 /*MODELDAT.rpm*/) >= 0 ? (s32)pp_ld_s16(m + 2000 /*MODELDAT.rpm*/) : -pp_ld_s16(m + 2000 /*MODELDAT.rpm*/)) < 600)
            {
                if (pp_ld_s16(m + 1628 /*MODELDAT.bog_state*/) == 0)
                    {
                        pp_st_s16(m + 1628 /*MODELDAT.bog_state*/, 1);
                    }
            }
        else
            {
                if (pp_ld_s16(m + 1628 /*MODELDAT.bog_state*/))
                    {
                        pp_st_s16(m + 1628 /*MODELDAT.bog_state*/, 3);
                    }
            }
        if (pp_ld_s8(m + 1996 /*MODELDAT.mode*/) == 2)
            {
                for (i = 0; i < 3; i++)
                    {
                        if (pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + (u32)i * 4u) > pp_ld_f32(m + 352 /*MODELDAT.peak_center_force*/ + 0 * 12u + (u32)i * 4u))
                            {
                                pp_st_f32(m + 352 /*MODELDAT.peak_center_force*/ + 0 * 12u + (u32)i * 4u, pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + (u32)i * 4u));
                            }
                        if (pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + (u32)i * 4u) < pp_ld_f32(m + 352 /*MODELDAT.peak_center_force*/ + 1 * 12u + (u32)i * 4u))
                            {
                                pp_st_f32(m + 352 /*MODELDAT.peak_center_force*/ + 1 * 12u + (u32)i * 4u, pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + (u32)i * 4u));
                            }
                        for (j = 0; j < 4; j++)
                            {
                                if (pp_ld_f32(m + 196 /*MODELDAT.BODYFORCE*/ + (u32)j * 12u + (u32)i * 4u) > pp_ld_f32(m + 328 /*MODELDAT.peak_body_force*/ + 0 * 12u + (u32)i * 4u))
                                    {
                                        pp_st_f32(m + 328 /*MODELDAT.peak_body_force*/ + 0 * 12u + (u32)i * 4u, pp_ld_f32(m + 196 /*MODELDAT.BODYFORCE*/ + (u32)j * 12u + (u32)i * 4u));
                                    }
                                if (pp_ld_f32(m + 196 /*MODELDAT.BODYFORCE*/ + (u32)j * 12u + (u32)i * 4u) < pp_ld_f32(m + 328 /*MODELDAT.peak_body_force*/ + 1 * 12u + (u32)i * 4u))
                                    {
                                        pp_st_f32(m + 328 /*MODELDAT.peak_body_force*/ + 1 * 12u + (u32)i * 4u, pp_ld_f32(m + 196 /*MODELDAT.BODYFORCE*/ + (u32)j * 12u + (u32)i * 4u));
                                    }
                            }
                    }
            }
        pp_st_f32(m + 304 /*MODELDAT.lastforce*/ + 0 * 4u, pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 0 * 4u));
        pp_st_f32(m + 304 /*MODELDAT.lastforce*/ + 1 * 4u, pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 1 * 4u));
        pp_st_f32(m + 304 /*MODELDAT.lastforce*/ + 2 * 4u, pp_ld_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 2 * 4u));
        pp_st_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 0 * 4u, pp_st_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 1 * 4u, pp_st_f32(m + 292 /*MODELDAT.CENTERFORCE*/ + 2 * 4u, 0.0f)));
        pp_st_f32(m + 316 /*MODELDAT.unk13C*/ + 0 * 4u, 0.0f);
        pp_st_f32(m + 316 /*MODELDAT.unk13C*/ + 1 * 4u, 0.0f);
        pp_st_f32(m + 316 /*MODELDAT.unk13C*/ + 2 * 4u, 0.0f);
    }
}

PPRet pp_thunk_func_800E3724(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E3724(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E3724 = { "func_800E3724", 0x800E3724u, "i", 'v', 32, pp_thunk_func_800E3724, 'g' };
