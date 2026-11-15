/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E15A0
 *   ROM addr : 0x800E15A0   size: 1280 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E15A0.c (byte-matched; lock src/blob/func_800E15A0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E15A0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E15A0(u32 state);

/* func_800E15A0 @ 0x800E15A0: mechanically ported by port.py */
void pp_func_800E15A0(u32 state)
{
    PP_FRAME(_fp, 24);
    {
        u32 rp;
        u32 fp;
        s32 i;
        f32 gain;
        f32 factor;
        u32 player;
        u32 model;
        s32 sign;
        pp_st_f32(((state + 28 /*State.sum*/) + (u32)(0) * 4u), ((f32)(0)));
        pp_st_f32(((state + 28 /*State.sum*/) + (u32)(1) * 4u), ((f32)(0)));
        pp_st_f32(((state + 28 /*State.sum*/) + (u32)(2) * 4u), ((f32)(0)));
        for ((((i = (s32)(0)), (rp = (u32)(((pp_ld_u32((state + 0 /*State.parameters*/)) + 112 /*Parameters.tireArm*/) + (u32)(0) * 12u)))), (fp = (u32)(((state + 100 /*State.tireForce*/) + (u32)(0) * 12u)))); (i < 4); (((++i), (rp += (u32)(3) * 4u)), (fp += (u32)(3) * 4u)))
            {
                {
                    pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32((rp + (u32)(0) * 4u)));
                    pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32((rp + (u32)(1) * 4u)));
                    pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32((rp + (u32)(2) * 4u)));
                }
                ;
                ({ u32 _t1 = ((_fp + 12) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32(((state + 1484 /*State.delta*/) + (u32)(i) * 4u))))); });
                {
                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((pp_ld_f32((fp + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))) - (pp_ld_f32((fp + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)))));
                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((pp_ld_f32((fp + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) - (pp_ld_f32((fp + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)))));
                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((pp_ld_f32((fp + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))) - (pp_ld_f32((fp + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)))));
                }
                ;
                {
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(0) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(1) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(2) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
                }
                ;
            }
        for ((((i = (s32)(0)), (rp = (u32)(((pp_ld_u32((state + 0 /*State.parameters*/)) + 112 /*Parameters.tireArm*/) + (u32)(0) * 12u)))), (fp = (u32)(((state + 196 /*State.bodyForce*/) + (u32)(0) * 12u)))); (i < 4); (((++i), (rp += (u32)(3) * 4u)), (fp += (u32)(3) * 4u)))
            {
                {
                    pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32((rp + (u32)(0) * 4u)));
                    pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32((rp + (u32)(1) * 4u)));
                    pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32((rp + (u32)(2) * 4u)));
                }
                ;
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), ((f32)(0)));
                {
                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((pp_ld_f32((fp + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))) - (pp_ld_f32((fp + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)))));
                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((pp_ld_f32((fp + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) - (pp_ld_f32((fp + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)))));
                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((pp_ld_f32((fp + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))) - (pp_ld_f32((fp + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)))));
                }
                ;
                {
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(0) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(1) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
                    pp_st_f32(((state + 28 /*State.sum*/) + (u32)(2) * 4u), (pp_ld_f32(((state + 28 /*State.sum*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
                }
                ;
            }
        if (((((((!((pp_ld_s32((state + 2004 /*State.flags*/)) & 16))) && (pp_ld_f32(((state + 1516 /*State.check*/) + (u32)(0) * 4u)) > 0x1.4000000000000p+2f)) && (pp_ld_f32(((state + 1516 /*State.check*/) + (u32)(1) * 4u)) > 0x1.4000000000000p+2f)) && (pp_ld_f32(((state + 1516 /*State.check*/) + (u32)(2) * 4u)) > 0x1.4000000000000p+2f)) && (pp_ld_f32(((state + 1516 /*State.check*/) + (u32)(3) * 4u)) > 0x1.4000000000000p+2f)) && (pp_ld_s32(0x8014A110u) != 6)))
            {
                if (pp_ld_s8((state + 1841 /*State.enabled*/)))
                    pp_st_s16((state + 1016 /*State.active*/), ((s16)(1)));
                else
                    pp_st_s16((state + 1016 /*State.active*/), ((s16)(0)));
                if (pp_ld_s16((state + 1016 /*State.active*/)))
                    {
                        (player = (u32)((0x80152818u + (u32)(pp_ld_s16((state + 1990 /*State.player*/))) * 952u)));
                        (model = (u32)(pp_ld_u32((player + 896 /*Player.model*/))));
                        if (model)
                            {
                                (gain = (f32)(pp_ld_f32((state + 1464 /*State.gain*/))));
                                (factor = (f32)(pp_ld_f32((state + 1008 /*State.factor*/))));
                                ({ u32 _t2 = ((state + 28 /*State.sum*/) + (u32)(0) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)(((pp_ld_f32((model + 20 /*Model.y*/)) * gain) * factor)))); });
                                if (pp_ld_s8(0x80140A04u))
                                    (sign = (s32)((-1)));
                                else
                                    (sign = (s32)(1));
                                ({ u32 _t3 = ((state + 28 /*State.sum*/) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)((((pp_ld_f32((pp_ld_u32((player + 896 /*Player.model*/)) + 16 /*Model.x*/)) * gain) * factor) * ((f32)(sign)))))); });
                            }
                    }
            }
        else
            pp_st_s16((state + 1016 /*State.active*/), ((s16)(0)));
        ({ u32 _t4 = ((state + 28 /*State.sum*/) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(pp_ld_f32(((state + 316 /*State.extra*/) + (u32)(0) * 4u))))); });
        ({ u32 _t5 = ((state + 28 /*State.sum*/) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(pp_ld_f32(((state + 316 /*State.extra*/) + (u32)(1) * 4u))))); });
        ({ u32 _t6 = ((state + 28 /*State.sum*/) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32(((state + 316 /*State.extra*/) + (u32)(2) * 4u))))); });
    }
}

PPRet pp_thunk_func_800E15A0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E15A0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E15A0 = { "func_800E15A0", 0x800E15A0u, "i", 'v', 32, pp_thunk_func_800E15A0, 'g' };
