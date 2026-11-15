/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E3724
 *   ROM addr : 0x800E3724   size: 600 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_sym_controls/group.c (byte-matched; lock src/blob/groups/frontier_sym_controls/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E3724.c (see docs/058). */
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
        u32 gc = (u32)((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*MODELDAT.net_node*/))) * 952u));
        pp_st_f32((m + 1588 /*MODELDAT.dt*/), pp_ld_f32((m + 1816 /*MODELDAT.in_modeltime*/)));
        pp_st_f32((m + 1592 /*MODELDAT.idt*/), (((f32)(1)) / pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32((m + 944 /*MODELDAT.steerangle*/), (pp_ld_f32((m + 964 /*MODELDAT.steergain*/)) * pp_ld_f32((m + 1824 /*MODELDAT.in_wheel*/))));
        pp_st_f32((m + 972 /*MODELDAT.clutch*/), pp_ld_f32((m + 1828 /*MODELDAT.in_clutch*/)));
        if ((((s32)(pp_ld_s8((gc + 239 /*CAR_DATA.place_locked*/)))) == 1))
            {
                pp_st_f32((m + 976 /*MODELDAT.throttle*/), 0x0.0p+0f);
            }
        else
            {
                pp_st_f32((m + 976 /*MODELDAT.throttle*/), pp_ld_f32((m + 1836 /*MODELDAT.in_throttle*/)));
            }
        if ((((s32)(pp_ld_s8(0x80152718u))) || ((s32)(pp_ld_s8((gc + 239 /*CAR_DATA.place_locked*/))))))
            {
                pp_st_f32((m + 980 /*MODELDAT.brake*/), 0x1.6666660000000p-1f);
                pp_st_f32((m + 976 /*MODELDAT.throttle*/), 0x0.0p+0f);
                pp_st_f32((m + 972 /*MODELDAT.clutch*/), 0x1.0000000000000p+0f);
            }
        else
            if (pp_ld_s8(0x8013FECBu))
                {
                    pp_st_f32((m + 980 /*MODELDAT.brake*/), 0x1.51eb860000000p-2f);
                    pp_st_f32((m + 976 /*MODELDAT.throttle*/), 0x0.0p+0f);
                    pp_st_f32((m + 972 /*MODELDAT.clutch*/), 0x1.0000000000000p+0f);
                }
            else
                {
                    pp_st_f32((m + 980 /*MODELDAT.brake*/), pp_ld_f32((m + 1832 /*MODELDAT.in_brake*/)));
                }
        if ((pp_ld_f32((m + 980 /*MODELDAT.brake*/)) > 0x1.fae1480000000p-1f))
            {
                pp_st_f32((m + 980 /*MODELDAT.brake*/), 0x1.0000000000000p+0f);
            }
        if ((!pp_ld_s8((m + 10 /*MODELDAT.autotrans*/))))
            {
                pp_st_s16((m + 1014 /*MODELDAT.commandgear*/), pp_st_s16((m + 1012 /*MODELDAT.gear*/), ((s16)(pp_ld_s8((m + 1840 /*MODELDAT.in_gear*/))))));
            }
        else
            {
                pp_st_s16((m + 1014 /*MODELDAT.commandgear*/), ((s16)(pp_ld_s8((m + 1840 /*MODELDAT.in_gear*/)))));
            }
        if ((pp_ld_s32((m + 1808 /*MODELDAT.flags*/)) < 0))
            {
                pp_st_s16((m + 1014 /*MODELDAT.commandgear*/), ((s16)(0)));
                pp_st_s16((m + 1012 /*MODELDAT.gear*/), ((s16)(0)));
                pp_st_f32((m + 972 /*MODELDAT.clutch*/), 0x1.0000000000000p+0f);
                pp_st_f32((m + 980 /*MODELDAT.brake*/), 0x1.0000000000000p+0f);
            }
        for (((i = (s32)(0)), (td = (u32)(((m + 1072 /*MODELDAT.tires*/) + (u32)(0) * 92u)))); (i < 4); ((++i), ({ u32 _o = td; td += 92u; td; })))
            {
                if ((pp_ld_f32((td + 72 /*tiredes.angvel*/)) > 0x0.0p+0f))
                    {
                        if ((pp_ld_f32((td + 72 /*tiredes.angvel*/)) < 0x1.4000000000000p+3f))
                            {
                                if ((pp_ld_f32((td + 72 /*tiredes.angvel*/)) < 0x1.0000000000000p+1f))
                                    {
                                        (rolloff = (f32)(0x0.0p+0f));
                                    }
                                else
                                    {
                                        (rolloff = (f32)((pp_ld_f32((td + 72 /*tiredes.angvel*/)) * 0x1.99999a0000000p-5f)));
                                    }
                            }
                        else
                            {
                                (rolloff = (f32)(0x1.0000000000000p+0f));
                            }
                    }
                else
                    {
                        if ((pp_ld_f32((td + 72 /*tiredes.angvel*/)) > (-0x1.4000000000000p+3f)))
                            {
                                if ((pp_ld_f32((td + 72 /*tiredes.angvel*/)) > (-0x1.0000000000000p+1f)))
                                    {
                                        (rolloff = (f32)(0x0.0p+0f));
                                    }
                                else
                                    {
                                        (rolloff = (f32)((pp_ld_f32((td + 72 /*tiredes.angvel*/)) * 0x1.99999a0000000p-5f)));
                                    }
                            }
                        else
                            {
                                (rolloff = (f32)((-0x1.0000000000000p+0f)));
                            }
                    }
                pp_st_f32(((m + 948 /*MODELDAT.torque*/) + (u32)(i) * 4u), (((-pp_ld_f32(((m + 988 /*MODELDAT.brakegain*/) + (u32)(i) * 4u))) * pp_ld_f32((m + 980 /*MODELDAT.brake*/))) * rolloff));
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
        if ((((s32)(pp_ld_s8((m + 1600 /*MODELDAT.crashflag*/)))) || ((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*MODELDAT.net_node*/))) * 952u) + 857 /*CAR_DATA.unk359*/))))))
            {
                pp_st_f32((m + 944 /*MODELDAT.steerangle*/), 0x0.0p+0f);
                pp_st_f32((m + 972 /*MODELDAT.clutch*/), 0x0.0p+0f);
                pp_st_f32((m + 980 /*MODELDAT.brake*/), 0x0.0p+0f);
                pp_st_f32((m + 976 /*MODELDAT.throttle*/), 0x0.0p+0f);
            }
        pp_call_v(0x800E32CCu, "i", "func_800E32CC", 1, pp_ai((u32)(m)));
        pp_call_v(0x800E2A64u, "i", "object_update_full", 1, pp_ai((u32)(m)));
        pp_call_v(0x800E0B20u, "i", "func_800E0B20", 1, pp_ai((u32)(m)));
        pp_st_s16((m + 2000 /*MODELDAT.rpm*/), pp_f2i_s16((((pp_ld_f32((m + 1032 /*MODELDAT.engangvel*/)) * 0x1.3193e80000000p+3f) * 0x1.cccccc0000000p-1f))));
        if (((((((s32)(pp_ld_s8((m + 10 /*MODELDAT.autotrans*/)))) == 0)) && ((pp_ld_f32((m + 976 /*MODELDAT.throttle*/)) > 0x1.0000000000000p-1f))) && ((((((((s32)(pp_ld_s16((m + 2000 /*MODELDAT.rpm*/)))) >= 0)) ? ((s32)(pp_ld_s16((m + 2000 /*MODELDAT.rpm*/)))) : (-((s32)(pp_ld_s16((m + 2000 /*MODELDAT.rpm*/))))))) < 600))))
            {
                if ((((s32)(pp_ld_s16((m + 1628 /*MODELDAT.bog_state*/)))) == 0))
                    {
                        pp_st_s16((m + 1628 /*MODELDAT.bog_state*/), ((s16)(1)));
                    }
            }
        else
            {
                if (pp_ld_s16((m + 1628 /*MODELDAT.bog_state*/)))
                    {
                        pp_st_s16((m + 1628 /*MODELDAT.bog_state*/), ((s16)(3)));
                    }
            }
        if ((((s32)(pp_ld_s8((m + 1996 /*MODELDAT.mode*/)))) == 2))
            {
                for ((i = (s32)(0)); (i < 3); (i++))
                    {
                        if ((pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(i) * 4u)) > pp_ld_f32((((m + 352 /*MODELDAT.peak_center_force*/) + (u32)(0) * 12u) + (u32)(i) * 4u))))
                            {
                                pp_st_f32((((m + 352 /*MODELDAT.peak_center_force*/) + (u32)(0) * 12u) + (u32)(i) * 4u), pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(i) * 4u)));
                            }
                        if ((pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(i) * 4u)) < pp_ld_f32((((m + 352 /*MODELDAT.peak_center_force*/) + (u32)(1) * 12u) + (u32)(i) * 4u))))
                            {
                                pp_st_f32((((m + 352 /*MODELDAT.peak_center_force*/) + (u32)(1) * 12u) + (u32)(i) * 4u), pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(i) * 4u)));
                            }
                        for ((j = (s32)(0)); (j < 4); (j++))
                            {
                                if ((pp_ld_f32((((m + 196 /*MODELDAT.BODYFORCE*/) + (u32)(j) * 12u) + (u32)(i) * 4u)) > pp_ld_f32((((m + 328 /*MODELDAT.peak_body_force*/) + (u32)(0) * 12u) + (u32)(i) * 4u))))
                                    {
                                        pp_st_f32((((m + 328 /*MODELDAT.peak_body_force*/) + (u32)(0) * 12u) + (u32)(i) * 4u), pp_ld_f32((((m + 196 /*MODELDAT.BODYFORCE*/) + (u32)(j) * 12u) + (u32)(i) * 4u)));
                                    }
                                if ((pp_ld_f32((((m + 196 /*MODELDAT.BODYFORCE*/) + (u32)(j) * 12u) + (u32)(i) * 4u)) < pp_ld_f32((((m + 328 /*MODELDAT.peak_body_force*/) + (u32)(1) * 12u) + (u32)(i) * 4u))))
                                    {
                                        pp_st_f32((((m + 328 /*MODELDAT.peak_body_force*/) + (u32)(1) * 12u) + (u32)(i) * 4u), pp_ld_f32((((m + 196 /*MODELDAT.BODYFORCE*/) + (u32)(j) * 12u) + (u32)(i) * 4u)));
                                    }
                            }
                    }
            }
        pp_st_f32(((m + 304 /*MODELDAT.lastforce*/) + (u32)(0) * 4u), pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(0) * 4u)));
        pp_st_f32(((m + 304 /*MODELDAT.lastforce*/) + (u32)(1) * 4u), pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(1) * 4u)));
        pp_st_f32(((m + 304 /*MODELDAT.lastforce*/) + (u32)(2) * 4u), pp_ld_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(2) * 4u)));
        pp_st_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(0) * 4u), pp_st_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(1) * 4u), pp_st_f32(((m + 292 /*MODELDAT.CENTERFORCE*/) + (u32)(2) * 4u), 0x0.0p+0f)));
        pp_st_f32(((m + 316 /*MODELDAT.unk13C*/) + (u32)(0) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + 316 /*MODELDAT.unk13C*/) + (u32)(1) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + 316 /*MODELDAT.unk13C*/) + (u32)(2) * 4u), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_800E3724(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E3724((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E3724 = { "func_800E3724", 0x800E3724u, "i", 'v', 32, pp_thunk_func_800E3724, 'g' };
