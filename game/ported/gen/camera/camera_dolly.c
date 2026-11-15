/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_dolly
 *   ROM addr : 0x800BC2BC   size: 2300 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_dolly.c (byte-matched; lock src/blob/camera_dolly.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_dolly.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_dolly(u32 m, u32 tirev, f32 normalforce, f32 torque, u32 tire, u32 sfp, u32 trp);

/* camera_dolly @ 0x800BC2BC: mechanically ported by port.py */
void pp_camera_dolly(u32 m, u32 tirev, f32 normalforce, f32 torque, u32 tire, u32 sfp, u32 trp)
{
    {
        f32 maxtraction;
        f32 maxtorque;
        f32 maxf;
        f32 Cfmax;
        f32 Afmax;
        f32 temp;
        f32 roadangvel;
        f32 ydot;
        f32 p;
        f32 k2;
        f32 k3;
        f32 l2;
        f32 l3;
        f32 patchvel;
        f32 patchspeed;
        f32 realtorque;
        f32 alpha;
        (realtorque = (f32)(torque));
        (temp = (f32)((pp_ld_f32((m + 1472 /*.mass*/)) * pp_ld_f32((tire + 0 /*.tradius*/)))));
        pp_st_s8((tire + 88 /*.slipflag*/), ((s8)(0)));
        (torque = (f32)(((temp * torque) / ((temp + (((f32)(0x1.0000000000000p+0)) / pp_ld_f32((tire + 20 /*.invmi*/))))))));
        if ((normalforce <= ((f32)(0))))
            {
                pp_st_f32(trp, pp_st_f32(sfp, ((f32)(0))));
                ({ u32 _t1 = (tire + 88 /*.slipflag*/); pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) + (s32)(3))); });
                ({ u32 _t2 = (tire + 72 /*.angvel*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(((realtorque * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                if ((pp_ld_f32((m + 980 /*.brake*/)) > ((f32)(0))))
                    {
                        ({ u32 _t3 = (tire + 72 /*.angvel*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)((((pp_ld_f32((m + 980 /*.brake*/)) * 0x1.f400000000000p+9f) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        if ((pp_ld_f32((tire + 72 /*.angvel*/)) < ((f32)(0))))
                            pp_st_f32((tire + 72 /*.angvel*/), ((f32)(0)));
                    }
                return;
            }
        (maxtraction = (f32)((pp_ld_f32((tire + 16 /*.Cfmax*/)) * normalforce)));
        (maxtorque = (f32)((maxtraction * pp_ld_f32((tire + 0 /*.tradius*/)))));
        (roadangvel = (f32)((pp_ld_f32((tirev + (u32)(2) * 4u)) / pp_ld_f32((tire + 0 /*.tradius*/)))));
        if ((pp_ld_f32((tire + 72 /*.angvel*/)) > roadangvel))
            {
                pp_st_f32((tire + 76 /*.sliptorque*/), maxtorque);
                ({ u32 _t4 = (tire + 72 /*.angvel*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                if ((pp_ld_f32((tire + 72 /*.angvel*/)) <= roadangvel))
                    {
                        pp_st_s8((tire + 88 /*.slipflag*/), ((s8)(10)));
                        pp_st_f32((tire + 72 /*.angvel*/), roadangvel);
                    }
                else
                    {
                        (patchvel = (f32)((pp_ld_f32((tirev + (u32)(2) * 4u)) - (pp_ld_f32((tire + 72 /*.angvel*/)) * pp_ld_f32((tire + 0 /*.tradius*/))))));
                        (patchspeed = (f32)(sqrtf(((patchvel * patchvel) + (pp_ld_f32((tirev + (u32)(0) * 4u)) * pp_ld_f32((tirev + (u32)(0) * 4u)))))));
                        if ((patchspeed == ((f32)(0))))
                            {
                                pp_st_f32(trp, maxtraction);
                                pp_st_f32(sfp, ((f32)(0)));
                            }
                        else
                            {
                                pp_st_f32(trp, (((-maxtraction) * patchvel) / patchspeed));
                                pp_st_f32(sfp, (((-maxtraction) * pp_ld_f32((tirev + (u32)(0) * 4u))) / patchspeed));
                            }
                        pp_st_s8((tire + 88 /*.slipflag*/), ((s8)(20)));
                        return;
                    }
            }
        else
            if ((pp_ld_f32((tire + 72 /*.angvel*/)) < roadangvel))
                {
                    pp_st_f32((tire + 76 /*.sliptorque*/), (-((f32)(maxtorque))));
                    if (((pp_ld_f32((m + 980 /*.brake*/)) > pp_ld_f32(0x80123E0Cu)) && (roadangvel > 0x1.4000000000000p+2f)))
                        pp_st_f32((tire + 72 /*.angvel*/), (roadangvel - (fabsf(pp_ld_f32((m + 944 /*.value944*/))) * ((roadangvel - pp_ld_f32((tire + 72 /*.angvel*/)))))));
                    else
                        ({ u32 _t5 = (tire + 72 /*.angvel*/); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                    if ((pp_ld_f32((tire + 72 /*.angvel*/)) >= roadangvel))
                        {
                            pp_st_f32((tire + 72 /*.angvel*/), roadangvel);
                            pp_st_s8((tire + 88 /*.slipflag*/), ((s8)(30)));
                        }
                    else
                        {
                            (patchvel = (f32)((pp_ld_f32((tirev + (u32)(2) * 4u)) - (pp_ld_f32((tire + 72 /*.angvel*/)) * pp_ld_f32((tire + 0 /*.tradius*/))))));
                            (patchspeed = (f32)(sqrtf(((patchvel * patchvel) + (pp_ld_f32((tirev + (u32)(0) * 4u)) * pp_ld_f32((tirev + (u32)(0) * 4u)))))));
                            if ((patchspeed == ((f32)(0))))
                                {
                                    pp_st_f32(trp, (-maxtraction));
                                    pp_st_f32(sfp, ((f32)(0)));
                                }
                            else
                                {
                                    pp_st_f32(trp, (((-maxtraction) * patchvel) / patchspeed));
                                    if ((pp_ld_f32((m + 1008 /*.speed*/)) > 0x1.4000000000000p+4f))
                                        {
                                            (patchspeed = (f32)(sqrtf(((pp_ld_f32((tirev + (u32)(2) * 4u)) * pp_ld_f32((tirev + (u32)(2) * 4u))) + (pp_ld_f32((tirev + (u32)(0) * 4u)) * pp_ld_f32((tirev + (u32)(0) * 4u)))))));
                                            pp_st_f32(sfp, (((-maxtraction) * pp_ld_f32((tirev + (u32)(0) * 4u))) / ((0x1.0000000000000p+1f + patchspeed))));
                                        }
                                    else
                                        pp_st_f32(sfp, (((-maxtraction) * pp_ld_f32((tirev + (u32)(0) * 4u))) / patchspeed));
                                }
                            pp_st_s8((tire + 88 /*.slipflag*/), ((s8)(40)));
                            return;
                        }
                }
        pp_st_f32((tire + 76 /*.sliptorque*/), ((f32)(0)));
        if ((torque != ((f32)(0))))
            {
                if ((torque >= maxtorque))
                    {
                        pp_st_f32(trp, maxtraction);
                        pp_st_f32(sfp, ((f32)(0)));
                        ({ u32 _t6 = (tire + 88 /*.slipflag*/); pp_st_s8(_t6, (s8)((s32)pp_ld_s8(_t6) + (s32)(4))); });
                        pp_st_f32((tire + 76 /*.sliptorque*/), maxtorque);
                        ({ u32 _t7 = (tire + 72 /*.angvel*/); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        return;
                    }
                if ((torque <= (-maxtorque)))
                    {
                        pp_st_f32(trp, (-((f32)(maxtraction))));
                        pp_st_f32(sfp, ((f32)(0)));
                        ({ u32 _t8 = (tire + 88 /*.slipflag*/); pp_st_s8(_t8, (s8)((s32)pp_ld_s8(_t8) + (s32)(5))); });
                        pp_st_f32((tire + 76 /*.sliptorque*/), (-((f32)(maxtorque))));
                        ({ u32 _t9 = (tire + 72 /*.angvel*/); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        return;
                    }
                pp_st_f32(trp, (torque / pp_ld_f32((tire + 0 /*.tradius*/))));
                (temp = (f32)((pp_ld_f32(trp) / normalforce)));
                (Cfmax = (f32)(sqrtf(((pp_ld_f32((tire + 16 /*.Cfmax*/)) * pp_ld_f32((tire + 16 /*.Cfmax*/))) - (temp * temp)))));
                (k2 = (f32)(((pp_ld_f32((tire + 32 /*.k1*/)) * pp_ld_f32((tire + 32 /*.k1*/))) / ((((f32)(3)) * Cfmax)))));
                (k3 = (f32)((((pp_ld_f32((tire + 32 /*.k1*/)) * pp_ld_f32((tire + 32 /*.k1*/))) * pp_ld_f32((tire + 32 /*.k1*/))) / (((((f32)(27)) * Cfmax) * Cfmax)))));
                (Afmax = (f32)(((((f32)(3)) * Cfmax) / pp_ld_f32((tire + 32 /*.k1*/)))));
            }
        else
            {
                pp_st_f32(trp, ((f32)(0)));
                (k2 = (f32)(pp_ld_f32((tire + 36 /*.k2*/))));
                (k3 = (f32)(pp_ld_f32((tire + 40 /*.k3*/))));
                (Cfmax = (f32)(pp_ld_f32((tire + 16 /*.Cfmax*/))));
                (Afmax = (f32)(pp_ld_f32((tire + 28 /*.Afmax*/))));
            }
        (l2 = (f32)(k2));
        (l3 = (f32)(k3));
        (maxf = (f32)((Cfmax * normalforce)));
        (alpha = (f32)(pp_call_f(0x800BC21Cu, "i", "func_800BC21C", 1, pp_ai((u32)(tirev)))));
        pp_st_f32((tire + 76 /*.sliptorque*/), ((f32)(0)));
        if ((alpha >= ((f32)(0))))
            {
                if ((alpha >= Afmax))
                    {
                        (ydot = (f32)((-((f32)(pp_ld_f32((tirev + (u32)(0) * 4u)))))));
                        ({ u32 _t10 = (tire + 68 /*.patchy*/); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) + (f32)((ydot * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        pp_st_f32(sfp, ((pp_ld_f32((tire + 4 /*.springK*/)) * pp_ld_f32((tire + 68 /*.patchy*/))) + (pp_ld_f32((tire + 8 /*.rubdamp*/)) * ydot)));
                        if ((pp_ld_f32(sfp) < (-maxf)))
                            {
                                pp_st_f32(sfp, (-((f32)(maxf))));
                                pp_st_f32((tire + 68 /*.patchy*/), (pp_ld_f32(sfp) / pp_ld_f32((tire + 4 /*.springK*/))));
                            }
                        ({ u32 _t11 = (tire + 88 /*.slipflag*/); pp_st_s8(_t11, (s8)((s32)pp_ld_s8(_t11) + (s32)(6))); });
                        pp_st_f32((tire + 76 /*.sliptorque*/), (pp_ld_f32(trp) * pp_ld_f32((tire + 0 /*.tradius*/))));
                        ({ u32 _t12 = (tire + 72 /*.angvel*/); pp_st_f32(_t12, (f32)((f32)pp_ld_f32(_t12) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        return;
                    }
                ({ u32 _t13 = (tire + 88 /*.slipflag*/); pp_st_s8(_t13, (s8)((s32)pp_ld_s8(_t13) + (s32)(7))); });
                (p = (f32)(((pp_ld_f32((tirev + (u32)(2) * 4u)) * pp_ld_f32((tire + 4 /*.springK*/))) / ((normalforce * (((pp_ld_f32((tire + 32 /*.k1*/)) - (l2 * alpha)) + ((l3 * alpha) * alpha))))))));
                if ((p < ((f32)(0))))
                    (p = (f32)((-((f32)(p)))));
                if (((p * pp_ld_f32((m + 1588 /*.dt*/))) < ((f32)(0x1.0000000000000p-1))))
                    {
                        (ydot = (f32)((((-p) * pp_ld_f32((tire + 68 /*.patchy*/))) - pp_ld_f32((tirev + (u32)(0) * 4u)))));
                        ({ u32 _t14 = (tire + 68 /*.patchy*/); pp_st_f32(_t14, (f32)((f32)pp_ld_f32(_t14) + (f32)((ydot * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        pp_st_f32(sfp, ((pp_ld_f32((tire + 4 /*.springK*/)) * pp_ld_f32((tire + 68 /*.patchy*/))) + (pp_ld_f32((tire + 8 /*.rubdamp*/)) * ydot)));
                        ({ u32 _t15 = (tire + 88 /*.slipflag*/); pp_st_s8(_t15, (s8)((s32)pp_ld_s8(_t15) + (s32)(100))); });
                    }
                else
                    {
                        pp_st_f32(sfp, ((-((((pp_ld_f32((tire + 32 /*.k1*/)) * alpha) - ((k2 * alpha) * alpha)) + (((k3 * alpha) * alpha) * alpha)))) * normalforce));
                        pp_st_f32((tire + 68 /*.patchy*/), (pp_ld_f32(sfp) / pp_ld_f32((tire + 4 /*.springK*/))));
                        ({ u32 _t16 = (tire + 88 /*.slipflag*/); pp_st_s8(_t16, (s8)((s32)pp_ld_s8(_t16) + (s32)(200))); });
                    }
            }
        else
            {
                if ((alpha <= (-Afmax)))
                    {
                        (ydot = (f32)((-((f32)(pp_ld_f32((tirev + (u32)(0) * 4u)))))));
                        ({ u32 _t17 = (tire + 68 /*.patchy*/); pp_st_f32(_t17, (f32)((f32)pp_ld_f32(_t17) + (f32)((ydot * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        pp_st_f32(sfp, ((pp_ld_f32((tire + 4 /*.springK*/)) * pp_ld_f32((tire + 68 /*.patchy*/))) + (pp_ld_f32((tire + 8 /*.rubdamp*/)) * ydot)));
                        if ((pp_ld_f32(sfp) > maxf))
                            {
                                pp_st_f32(sfp, maxf);
                                pp_st_f32((tire + 68 /*.patchy*/), (pp_ld_f32(sfp) / pp_ld_f32((tire + 4 /*.springK*/))));
                            }
                        ({ u32 _t18 = (tire + 88 /*.slipflag*/); pp_st_s8(_t18, (s8)((s32)pp_ld_s8(_t18) + (s32)(8))); });
                        pp_st_f32((tire + 76 /*.sliptorque*/), (pp_ld_f32(trp) * pp_ld_f32((tire + 0 /*.tradius*/))));
                        ({ u32 _t19 = (tire + 72 /*.angvel*/); pp_st_f32(_t19, (f32)((f32)pp_ld_f32(_t19) + (f32)(((((realtorque - pp_ld_f32((tire + 76 /*.sliptorque*/)))) * pp_ld_f32((tire + 20 /*.invmi*/))) * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        return;
                    }
                ({ u32 _t20 = (tire + 88 /*.slipflag*/); pp_st_s8(_t20, (s8)((s32)pp_ld_s8(_t20) + (s32)(9))); });
                (p = (f32)(((pp_ld_f32((tirev + (u32)(2) * 4u)) * pp_ld_f32((tire + 4 /*.springK*/))) / ((normalforce * (((pp_ld_f32((tire + 32 /*.k1*/)) + (l2 * alpha)) + ((l3 * alpha) * alpha))))))));
                if ((p < ((f32)(0))))
                    (p = (f32)((-((f32)(p)))));
                if (((p * pp_ld_f32((m + 1588 /*.dt*/))) < ((f32)(0x1.0000000000000p-1))))
                    {
                        (ydot = (f32)((((-p) * pp_ld_f32((tire + 68 /*.patchy*/))) - pp_ld_f32((tirev + (u32)(0) * 4u)))));
                        ({ u32 _t21 = (tire + 68 /*.patchy*/); pp_st_f32(_t21, (f32)((f32)pp_ld_f32(_t21) + (f32)((ydot * pp_ld_f32((m + 1588 /*.dt*/)))))); });
                        pp_st_f32(sfp, ((pp_ld_f32((tire + 4 /*.springK*/)) * pp_ld_f32((tire + 68 /*.patchy*/))) + (pp_ld_f32((tire + 8 /*.rubdamp*/)) * ydot)));
                        ({ u32 _t22 = (tire + 88 /*.slipflag*/); pp_st_s8(_t22, (s8)((s32)pp_ld_s8(_t22) + (s32)(100))); });
                    }
                else
                    {
                        pp_st_f32(sfp, ((-((((pp_ld_f32((tire + 32 /*.k1*/)) * alpha) + ((k2 * alpha) * alpha)) + (((k3 * alpha) * alpha) * alpha)))) * normalforce));
                        pp_st_f32((tire + 68 /*.patchy*/), (pp_ld_f32(sfp) / pp_ld_f32((tire + 4 /*.springK*/))));
                        ({ u32 _t23 = (tire + 88 /*.slipflag*/); pp_st_s8(_t23, (s8)((s32)pp_ld_s8(_t23) + (s32)(200))); });
                    }
            }
    }
}

PPRet pp_thunk_camera_dolly(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_dolly((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f, (f32)a[3].v.f, (u32)a[4].v.i, (u32)a[5].v.i, (u32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_camera_dolly = { "camera_dolly", 0x800BC2BCu, "iiffiii", 'v', 32, pp_thunk_camera_dolly, 'g' };
