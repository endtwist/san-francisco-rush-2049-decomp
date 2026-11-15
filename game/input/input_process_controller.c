/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : input_process_controller
 *   ROM addr : 0x800AD734   size: 1452 bytes   image: game
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/group.c : input_process_controller (draft_c, whole)
 *   oracle   : PASS 152/152 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static f32 pp_lsq(u32 v);
static s32 pp_func_800AD4C8(u32 a, u32 p, u32 out, f32 rad2);
static s32 pp_func_800AD5D0(u32 arg0, s32 arg1, u32 arg2);
static void pp_func_800AD650(u32 arg0, u32 arg1);
s16 pp_input_process_controller(u32 p1, u32 p2, u32 out, u32 poly, u32 outIdx, s32 flag, u32 vcOut, u32 mat, f32 rad2);

static /* lsq @ 0x00000000: mechanically ported by port.py */
f32 pp_lsq(u32 v)
{
    {
        return (((pp_ld_f32((v + (u32)(0) * 4u)) * pp_ld_f32((v + (u32)(0) * 4u)))) + ((pp_ld_f32((v + (u32)(2) * 4u)) * pp_ld_f32((v + (u32)(2) * 4u)))));
    }
}

static /* func_800AD4C8 @ 0x800AD4C8: mechanically ported by port.py */
s32 pp_func_800AD4C8(u32 a, u32 p, u32 out, f32 rad2)
{
    {
        f32 t;
        (t = (f32)((((((pp_ld_f32((a + (u32)(2) * 4u)) * pp_ld_f32((p + (u32)(2) * 4u)))) + ((pp_ld_f32((p + (u32)(0) * 4u)) * pp_ld_f32((a + (u32)(0) * 4u)))))) / pp_lsq(a))));
        if ((t < 0x0.0p+0f))
            {
                pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32(((0x8011418Cu + (u32)(3) * 12u) + (u32)(0) * 4u)) - pp_ld_f32((p + (u32)(0) * 4u))));
                pp_st_f32((out + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32(((0x8011418Cu + (u32)(3) * 12u) + (u32)(2) * 4u)) - pp_ld_f32((p + (u32)(2) * 4u))));
            }
        else
            if ((t > 0x1.0000000000000p+0f))
                {
                    pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32((a + (u32)(0) * 4u)) - pp_ld_f32((p + (u32)(0) * 4u))));
                    pp_st_f32((out + (u32)(1) * 4u), 0x0.0p+0f);
                    pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32((a + (u32)(2) * 4u)) - pp_ld_f32((p + (u32)(2) * 4u))));
                }
            else
                {
                    pp_st_f32((out + (u32)(0) * 4u), (((pp_ld_f32((a + (u32)(0) * 4u)) * t)) - pp_ld_f32((p + (u32)(0) * 4u))));
                    pp_st_f32((out + (u32)(1) * 4u), 0x0.0p+0f);
                    pp_st_f32((out + (u32)(2) * 4u), (((pp_ld_f32((a + (u32)(2) * 4u)) * t)) - pp_ld_f32((p + (u32)(2) * 4u))));
                }
        if ((rad2 <= ((((pp_ld_f32((out + (u32)(0) * 4u)) * pp_ld_f32((out + (u32)(0) * 4u)))) + ((pp_ld_f32((out + (u32)(2) * 4u)) * pp_ld_f32((out + (u32)(2) * 4u))))))))
            {
                return 0;
            }
        return 1;
    }
}

static /* func_800AD5D0 @ 0x800AD5D0: mechanically ported by port.py */
s32 pp_func_800AD5D0(u32 arg0, s32 arg1, u32 arg2)
{
    {
        u32 val;
        s32 cnt;
        s32 t;
        if ((arg1 > 0))
            {
                do
                    {
                        (val = (u32)(((u32)((((((s32)(pp_ld_u8((arg0 + (u32)(0) * 1u)))) << 8)) + ((s32)(pp_ld_u8((arg0 + (u32)(1) * 1u)))))))));
                        (arg0 += (u32)(2) * 1u);
                        if ((((arg1 >= 2)) && ((((t = (s32)(((s32)(pp_ld_u8(arg0)))))), ((t >= 224))))))
                            {
                                (cnt = (s32)((t & (~224))));
                                (arg0 += (u32)(1) * 1u);
                            }
                        else
                            {
                                (cnt = (s32)(0));
                            }
                        (arg1 = (s32)((((arg1 - cnt)) - 1)));
                        do
                            {
                                pp_st_s16(arg2, ((s16)(val)));
                                (cnt = (s32)((s32)cnt - (s32)(1)));
                                (val = (u32)((u32)val + (u32)(((u32)(1)))));
                                (arg2 += (u32)(1) * 2u);
                            }
                        while ((cnt >= 0));
                    }
                while ((arg1 > 0));
            }
        (val = (u32)(((u32)((((((s32)(pp_ld_u8((arg0 + (u32)(0) * 1u)))) << 8)) + ((s32)(pp_ld_u8((arg0 + (u32)(1) * 1u)))))))));
        return ((s32)((val & ((u32)(65535)))));
    }
}

static /* func_800AD650 @ 0x800AD650: mechanically ported by port.py */
void pp_func_800AD650(u32 arg0, u32 arg1)
{
    {
        u32 o = (u32)(((u32)(arg1)));
        u32 p = (u32)(((u32)(arg0)));
        pp_st_f32((o + (u32)(0) * 4u), (((f32)(pp_ld_s16((p + (u32)(0) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(1) * 4u), (((f32)(pp_ld_s16((p + (u32)(1) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(2) * 4u), (((f32)(pp_ld_s16((p + (u32)(2) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(3) * 4u), (((f32)(pp_ld_s16((p + (u32)(3) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(4) * 4u), (((f32)(pp_ld_s16((p + (u32)(4) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(5) * 4u), (((f32)(pp_ld_s16((p + (u32)(5) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(6) * 4u), (((f32)(pp_ld_s16((p + (u32)(6) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(7) * 4u), (((f32)(pp_ld_s16((p + (u32)(7) * 2u)))) * 0x1.0000000000000p-14f));
        pp_st_f32((o + (u32)(8) * 4u), (((f32)(pp_ld_s16((p + (u32)(8) * 2u)))) * 0x1.0000000000000p-14f));
    }
}

/* input_process_controller @ 0x800AD734: mechanically ported by port.py */
s16 pp_input_process_controller(u32 p1, u32 p2, u32 out, u32 poly, u32 outIdx, s32 flag, u32 vcOut, u32 mat, f32 rad2)
{
    PP_FRAME(_fp, 120);
    {
        s32 k;
        u32 n;
        s32 res;
        f32 t;
        f32 c;
        s32 i;
        u32 e;
        (res = (s32)(1));
        pp_func_800AD650(((u32)((poly + 4 /*Poly.body*/))), ((u32)(mat)));
        (n = (u32)(((u32)((((s32)(pp_ld_u16((poly + 2 /*Poly.cnt*/)))) & 15)))));
        pp_st_s16(outIdx, ((s16)(pp_func_800AD5D0(((u32)(((pp_ld_s32(0x80152568u) + ((s32)(pp_ld_u16((poly + 22 /*Poly.off*/)))))))), ((s32)(n)), ((u32)((_fp + 0)))))));
        (i = (s32)(((s32)(pp_ld_u16(((_fp + 0) + (u32)(0) * 2u))))));
        (e = (u32)(((u32)(i) * 8u + (u32)(pp_ld_u32(0x8015201Cu)))));
        pp_st_f32(((_fp + 80) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 0 /*PV.x*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 80) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 2 /*PV.y*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 80) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 4 /*PV.z*/)))) << 5)) + ((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 56) + (u32)(0) * 4u), (pp_ld_f32((p1 + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(1) * 4u), (pp_ld_f32((p1 + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(2) * 4u), (pp_ld_f32((p1 + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 56))))), pp_ai((u32)(((u32)((_fp + 32))))), pp_ai((u32)(((u32)(mat)))));
        if ((pp_ld_f32(((_fp + 32) + (u32)(1) * 4u)) < 0x0.0p+0f))
            {
                return ((s16)(0));
            }
        pp_st_f32(((_fp + 56) + (u32)(0) * 4u), (pp_ld_f32((p2 + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(1) * 4u), (pp_ld_f32((p2 + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(2) * 4u), (pp_ld_f32((p2 + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 80) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 56))))), pp_ai((u32)(((u32)((_fp + 44))))), pp_ai((u32)(((u32)(mat)))));
        if ((pp_ld_f32(((_fp + 44) + (u32)(1) * 4u)) > 0x0.0p+0f))
            {
                return ((s16)(0));
            }
        pp_st_f32(((_fp + 56) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 32) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 44) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 32) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 56) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 32) + (u32)(2) * 4u))));
        if ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) > 0x0.0p+0f))
            {
                return ((s16)(0));
            }
        if ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) < 0x0.0p+0f))
            {
                (t = (f32)((pp_ld_f32(((_fp + 32) + (u32)(1) * 4u)) / pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)))));
                ({ u32 _t1 = ((_fp + 32) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)((pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) * t)))); });
                ({ u32 _t2 = ((_fp + 32) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) * t)))); });
                ({ u32 _t3 = ((_fp + 32) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)((pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) * t)))); });
            }
        (i = (s32)(((s32)(pp_ld_u16(((_fp + 0) + (u32)((n - ((u32)(1)))) * 2u))))));
        (e = (u32)(((u32)(i) * 8u + (u32)(pp_ld_u32(0x8015201Cu)))));
        pp_st_f32(((_fp + 68) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 0 /*PV.x*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 68) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 2 /*PV.y*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 68) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 4 /*PV.z*/)))) << 5)) + ((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31)))))) * 0x1.0000000000000p-5f));
        (c = (f32)((((((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 32) + (u32)(2) * 4u)))) * pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)))) - ((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 32) + (u32)(0) * 4u)))) * pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)))))));
        if ((c < ((f32)(0))))
            {
                if ((flag > 0))
                    {
                        return ((s16)(0));
                    }
                if ((pp_func_800AD4C8((_fp + 68), (_fp + 32), vcOut, rad2) == 0))
                    {
                        return ((s16)(0));
                    }
                (res = (s32)((-1)));
                goto done;
            }
        (i = (s32)(((s32)(pp_ld_u16(((_fp + 0) + (u32)(1) * 2u))))));
        (e = (u32)(((u32)(i) * 8u + (u32)(pp_ld_u32(0x8015201Cu)))));
        pp_st_f32(((_fp + 68) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 0 /*PV.x*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 68) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 2 /*PV.y*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
        pp_st_f32(((_fp + 68) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 4 /*PV.z*/)))) << 5)) + ((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31)))))) * 0x1.0000000000000p-5f));
        (c = (f32)((((pp_ld_f32(((_fp + 32) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)))) - ((pp_ld_f32(((_fp + 32) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)))))));
        if ((c < ((f32)(0))))
            {
                if ((flag > 0))
                    {
                        return ((s16)(0));
                    }
                if ((pp_func_800AD4C8((_fp + 68), (_fp + 32), vcOut, rad2) == 0))
                    {
                        return ((s16)(0));
                    }
                (res = (s32)((-1)));
                goto done;
            }
        for ((k = (s32)(2)); (((u32)(k)) < n); (k++))
            {
                pp_st_f32(((_fp + 92) + (u32)(0) * 4u), pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)));
                pp_st_f32(((_fp + 92) + (u32)(2) * 4u), pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)));
                (i = (s32)(((s32)(pp_ld_u16(((_fp + 0) + (u32)(k) * 2u))))));
                (e = (u32)(((u32)(i) * 8u + (u32)(pp_ld_u32(0x8015201Cu)))));
                pp_st_f32(((_fp + 68) + (u32)(0) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 0 /*PV.x*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31744)) >> 10)))))) * 0x1.0000000000000p-5f));
                pp_st_f32(((_fp + 68) + (u32)(1) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 2 /*PV.y*/)))) << 5)) + ((((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 992)) >> 5)))))) * 0x1.0000000000000p-5f));
                pp_st_f32(((_fp + 68) + (u32)(2) * 4u), (((f32)(((((((s32)(pp_ld_s16((e + 4 /*PV.z*/)))) << 5)) + ((((s32)(pp_ld_u16((e + 6 /*PV.w*/)))) & 31)))))) * 0x1.0000000000000p-5f));
                pp_st_f32(((_fp + 56) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 92) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 56) + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 56) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 92) + (u32)(2) * 4u))));
                pp_st_f32(((_fp + 104) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 32) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 92) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 104) + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 104) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 32) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 92) + (u32)(2) * 4u))));
                (c = (f32)((((pp_ld_f32(((_fp + 104) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)))) - ((pp_ld_f32(((_fp + 104) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)))))));
                if ((c < ((f32)(0))))
                    {
                        if ((flag > 0))
                            {
                                return ((s16)(0));
                            }
                        if ((pp_func_800AD4C8((_fp + 56), (_fp + 104), vcOut, rad2) == 0))
                            {
                                return ((s16)(0));
                            }
                        (res = (s32)((-1)));
                        goto done;
                    }
            }
done:
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 32))))), pp_ai((u32)(((u32)(out)))), pp_ai((u32)(((u32)(mat)))));
        pp_st_f32((out + (u32)(0) * 4u), (pp_ld_f32((out + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 80) + (u32)(0) * 4u))));
        pp_st_f32((out + (u32)(1) * 4u), (pp_ld_f32((out + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 80) + (u32)(1) * 4u))));
        pp_st_f32((out + (u32)(2) * 4u), (pp_ld_f32((out + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 80) + (u32)(2) * 4u))));
        return ((s16)(res));
    }
}

PPRet pp_thunk_input_process_controller(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_input_process_controller((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i, (s32)a[5].v.i, (u32)a[6].v.i, (u32)a[7].v.i, (f32)a[8].v.f);
    return r;
}
const PPPortInfo pp_info_input_process_controller = { "input_process_controller", 0x800AD734u, "iiiiiiiif", 'i', 16, pp_thunk_input_process_controller, 'g' };
