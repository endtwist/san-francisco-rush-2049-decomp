/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E3430
 *   ROM addr : 0x800E3430   size: 756 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_sym_controls/group.c (byte-matched; lock src/blob/groups/frontier_sym_controls/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E3430.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E3430(u32 m);

/* func_800E3430 @ 0x800E3430: mechanically ported by port.py */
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

PPRet pp_thunk_func_800E3430(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E3430((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E3430 = { "func_800E3430", 0x800E3430u, "i", 'v', 32, pp_thunk_func_800E3430, 'g' };
