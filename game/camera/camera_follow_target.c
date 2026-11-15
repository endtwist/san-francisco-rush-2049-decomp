/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_follow_target
 *   ROM addr : 0x800BCBB8   size: 812 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_follow_target.c (byte-matched; lock src/blob/camera_follow_target.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_follow_target.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_follow_target(u32 m, u32 tirev, u32 tireuvs, u32 tire, f32 torque, u32 forcevec, f32 suscomp, f32 otsuscomp, f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract);

/* camera_follow_target @ 0x800BCBB8: mechanically ported by port.py */
void pp_camera_follow_target(u32 m, u32 tirev, u32 tireuvs, u32 tire, f32 torque, u32 forcevec, f32 suscomp, f32 otsuscomp, f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract)
{
    PP_FRAME(_fp, 24);
    {
        f32 wheelalpha;
        f32 spd;
        f32 temp;
        f32 normal;
        f32 maxnorm;
        f32 damping;
        f32 arforce;
        if (((suscomp > 0x0.0p+0f) && (otsuscomp > 0x0.0p+0f)))
            {
                (arforce = (f32)((((suscomp - otsuscomp)) * arspringrate)));
            }
        else
            {
                (arforce = (f32)(0x0.0p+0f));
            }
        if ((pp_ld_f32((tirev + (u32)(1) * 4u)) < 0x0.0p+0f))
            {
                (damping = (f32)(cdamping));
            }
        else
            {
                (damping = (f32)(rdamping));
            }
        if ((suscomp > 0x1.4000000000000p+3f))
            {
                if ((pp_ld_f32((tirev + (u32)(1) * 4u)) < 0x1.0000000000000p+0f))
                    {
                        pp_st_f32(((_fp + 8) + (u32)(1) * 4u), (((((0x1.0000000000000p+0f - pp_ld_f32((tirev + (u32)(1) * 4u)))) * pp_ld_f32((m + 1472 /*.mass*/))) * (-0x1.0000000000000p-2f)) * pp_ld_f32((m + 1592 /*.idt*/))));
                    }
                else
                    {
                        pp_st_f32(((_fp + 8) + (u32)(1) * 4u), ((arforce + (suscomp * springrate)) - (pp_ld_f32((tirev + (u32)(1) * 4u)) * damping)));
                    }
            }
        else
            if ((suscomp > 0x0.0p+0f))
                {
                    pp_st_f32(((_fp + 8) + (u32)(1) * 4u), ((arforce + (suscomp * springrate)) - (pp_ld_f32((tirev + (u32)(1) * 4u)) * damping)));
                }
            else
                {
                    pp_st_f32(((_fp + 8) + (u32)(1) * 4u), ((f32)(0)));
                }
        ({ u32 _t1 = ((_fp + 8) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)((pp_ld_f32((m + 1592 /*.idt*/)) * (((pp_ld_f32((m + 1592 /*.idt*/)) * pp_ld_f32(0x80123E10u)) - pp_ld_f32(0x80123E14u))))))); });
        (normal = (f32)(pp_ld_f32(((_fp + 8) + (u32)(1) * 4u))));
        if ((normal < 0x0.0p+0f))
            {
                (normal = (f32)(((f32)(0))));
                pp_st_f32(((_fp + 8) + (u32)(1) * 4u), ((f32)(0)));
            }
        else
            if ((normal > pp_ld_f32((m + 1468 /*.weight*/))))
                {
                    (normal = (f32)(pp_ld_f32((m + 1468 /*.weight*/))));
                }
        pp_call_v(0x800BC2BCu, "iiffiii", "camera_dolly", 7, pp_ai((u32)(m)), pp_ai((u32)(tirev)), pp_af(normal), pp_af(torque), pp_ai((u32)(tire)), pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 4))));
        if (((tire == ((m + 1072 /*.tires*/) + (u32)(2) * 92u)) || (tire == ((m + 1072 /*.tires*/) + (u32)(3) * 92u))))
            {
                ({ u32 _t2 = (_fp + 4); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(pp_ld_f32(((0x80111130u + (u32)(pp_ld_s8((m + 12 /*.unkC*/))) * 12u) + (u32)(pp_ld_s8((m + 11 /*.unkB*/))) * 4u))))); });
                ({ u32 _t3 = (_fp + 4); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)((0x1.0000000000000p+0f + (((pp_ld_f32(((0x80110F80u + (u32)(pp_ld_s8((m + 9 /*.unk9*/))) * 24u) + (u32)(pp_ld_s16((m + 1012 /*.unk3F4*/))) * 4u)) - ((f32)(1)))) * ((0x1.0000000000000p+0f - fabsf(pp_ld_f32((m + 1824 /*.unk720*/)))))))))); });
                ({ u32 _t4 = (_fp + 4); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)(pp_ld_f32((pp_ld_u32((m + 4 /*.sub*/)) + 24 /*.unk18*/))))); });
                ({ u32 _t5 = (_fp + 0); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)((pp_ld_f32((m + 1456 /*.unk5B0*/)) * ((0x1.0000000000000p+0f - (pp_ld_f32((pp_ld_u32((m + 4 /*.sub*/)) + 28 /*.unk1C*/)) * pp_ld_f32(0x80123E18u)))))))); });
                if (poortract)
                    {
                        ({ u32 _t6 = (_fp + 0); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) * (f32)((((((s32)(pp_ld_s8(0x80142DB0u))) == 2)) ? pp_ld_f32(0x80123E1Cu) : ((pp_ld_f32((m + 1460 /*.unk5B4*/)) * pp_ld_f32(0x80123E20u)) + pp_ld_f32(0x80123E24u)))))); });
                    }
            }
        pp_st_f32(((_fp + 8) + (u32)(2) * 4u), pp_ld_f32((_fp + 4)));
        pp_st_f32(((_fp + 8) + (u32)(0) * 4u), pp_ld_f32((_fp + 0)));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 8))), pp_ai((u32)(forcevec)), pp_ai((u32)(tireuvs)));
        pp_st_f32((tire + 80 /*.sideforce*/), pp_ld_f32((_fp + 0)));
        pp_st_f32((tire + 84 /*.traction*/), pp_ld_f32((_fp + 4)));
    }
}

PPRet pp_thunk_camera_follow_target(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_follow_target((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (f32)a[4].v.f, (u32)a[5].v.i, (f32)a[6].v.f, (f32)a[7].v.f, (f32)a[8].v.f, (f32)a[9].v.f, (f32)a[10].v.f, (f32)a[11].v.f, (s32)a[12].v.i);
    return r;
}
const PPPortInfo pp_info_camera_follow_target = { "camera_follow_target", 0x800BCBB8u, "iiiififfffffi", 'v', 32, pp_thunk_camera_follow_target, 'g' };
