/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E2AC4
 *   ROM addr : 0x800E2AC4   size: 428 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/codex_physics_clutch/group.c (byte-matched; lock src/blob/groups/codex_physics_clutch/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E2AC4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E2AC4(u32 m);

/* func_800E2AC4 @ 0x800E2AC4: mechanically ported by port.py */
void pp_func_800E2AC4(u32 m)
{
    {
        f32 totratsq;
        f32 curclmaxt;
        f32 angvel;
        s32 was_slipping;
        (totratsq = (f32)((pp_ld_f32((m + 1068 /*Model2056.totalratio*/)) * pp_ld_f32((m + 1068 /*Model2056.totalratio*/)))));
        if ((pp_ld_f32((m + 1032 /*Model2056.engangvel*/)) < ((f32)(((((f64)(1000)) * (((0x1.0000000000000p+1 * 0x1.921f9f01b866ep+1) / 0x1.e000000000000p+5))))))))
            pp_st_f32((m + 1032 /*Model2056.engangvel*/), ((f32)(((((f64)(1000)) * (((0x1.0000000000000p+1 * 0x1.921f9f01b866ep+1) / 0x1.e000000000000p+5)))))));
        if ((((f32)(0x1.999999999999ap-1)) < pp_ld_f32((m + 972 /*Model2056.clutch*/))))
            (curclmaxt = (f32)(((f32)(0))));
        else
            (curclmaxt = (f32)(((((((f32)(0x1.999999999999ap-1)) - pp_ld_f32((m + 972 /*Model2056.clutch*/)))) * ((f32)(0x1.4000000000000p+0))) * pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 168 /*Parameters.clutchmaxt*/)))));
        if (((((s32)(pp_ld_s16((m + 1012 /*Model2056.gear*/)))) == 0) || (curclmaxt == ((f32)(0)))))
            {
                pp_st_f32((m + 1056 /*Model2056.clutchtorque*/), ((f32)(0)));
                pp_st_f32((m + 1040 /*Model2056.dwtorque*/), ((f32)(0)));
                pp_st_f32((m + 1060 /*Model2056.clutchangvel*/), pp_ld_f32((m + 1032 /*Model2056.engangvel*/)));
                ({ u32 _t1 = (m + 1032 /*Model2056.engangvel*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(((pp_ld_f32((m + 1028 /*Model2056.engtorque*/)) * pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 160 /*Parameters.enginvmi*/))) * pp_ld_f32((m + 1588 /*Model2056.dt*/)))))); });
                pp_st_f32((m + 1048 /*Model2056.efdwinvmi*/), pp_ld_f32((m + 1044 /*Model2056.dwinvmi*/)));
                return;
            }
        (curclmaxt = (f32)((f32)curclmaxt * (f32)(pp_ld_f32((pp_ld_u32((m + 4 /*Model2056.tuning*/)) + 16 /*Tuning.clutch_gain*/)))));
        pp_st_f32((m + 1060 /*Model2056.clutchangvel*/), (pp_ld_f32((m + 1052 /*Model2056.dwangvel*/)) * pp_ld_f32((m + 1068 /*Model2056.totalratio*/))));
        (was_slipping = (s32)(0));
        if ((pp_ld_f32((m + 1032 /*Model2056.engangvel*/)) > pp_ld_f32((m + 1060 /*Model2056.clutchangvel*/))))
            (was_slipping = (s32)(1));
        if (was_slipping)
            pp_st_f32((m + 1056 /*Model2056.clutchtorque*/), curclmaxt);
        else
            pp_st_f32((m + 1056 /*Model2056.clutchtorque*/), (-curclmaxt));
        (angvel = (f32)(((((pp_ld_f32((m + 1028 /*Model2056.engtorque*/)) - pp_ld_f32((m + 1056 /*Model2056.clutchtorque*/)))) * pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 160 /*Parameters.enginvmi*/))) * pp_ld_f32((m + 1588 /*Model2056.dt*/)))));
        if ((((((pp_ld_f32((m + 1032 /*Model2056.engangvel*/)) + angvel)) > pp_ld_f32((m + 1060 /*Model2056.clutchangvel*/)))) ^ was_slipping))
            {
                pp_st_f32((m + 1032 /*Model2056.engangvel*/), pp_ld_f32((m + 1060 /*Model2056.clutchangvel*/)));
                pp_st_f32((m + 1056 /*Model2056.clutchtorque*/), pp_ld_f32((m + 1028 /*Model2056.engtorque*/)));
            }
        else
            ({ u32 _t2 = (m + 1032 /*Model2056.engangvel*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(angvel))); });
        pp_st_f32((m + 1048 /*Model2056.efdwinvmi*/), (((f32)(0x1.0000000000000p+0)) / (((((f32)(0x1.0000000000000p+0)) / pp_ld_f32((m + 1044 /*Model2056.dwinvmi*/))) + (totratsq / pp_ld_f32((pp_ld_u32((m + 0 /*Model2056.parameters*/)) + 160 /*Parameters.enginvmi*/)))))));
        pp_st_f32((m + 1040 /*Model2056.dwtorque*/), (pp_ld_f32((m + 1056 /*Model2056.clutchtorque*/)) * pp_ld_f32((m + 1068 /*Model2056.totalratio*/))));
    }
}

PPRet pp_thunk_func_800E2AC4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E2AC4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E2AC4 = { "func_800E2AC4", 0x800E2AC4u, "i", 'v', 32, pp_thunk_func_800E2AC4, 'g' };
