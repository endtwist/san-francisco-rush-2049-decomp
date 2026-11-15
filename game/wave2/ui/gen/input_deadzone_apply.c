/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : input_deadzone_apply
 *   ROM addr : 0x800ADD58   size: 3580 bytes   image: game
 *   source   : tools/port2/ui/wrap/input_deadzone_apply.c : input_deadzone_apply (attempt, slice)
 *   oracle   : PASS 30/30 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

u32 pp_input_deadzone_apply(u32 start, u32 end, u32 mat, f32 radius, s32 snap, s32 skipType);

/* input_deadzone_apply @ 0x800ADD58: mechanically ported by port.py */
u32 pp_input_deadzone_apply(u32 start, u32 end, u32 mat, f32 radius, s32 snap, s32 skipType)
{
    PP_FRAME(_fp, 168);
    {
        u32 i;
        f32 t;
        s16 mx;
        s16 mz;
        u8 n;
        s16 W;
        u16 bestIdx;
        s32 Y;
        s16 minx;
        s16 maxx;
        s16 minz;
        s16 maxz;
        f32 x;
        f32 z;
        u32 node;
        u32 endNode;
        u32 poly;
        u32 best;
        u32 off;
        u32 p;
        (best = (u32)(((u32)((((u32)(0)))))));
        pp_st_f32(((_fp + 44) + (u32)(0) * 4u), pp_ld_f32((start + (u32)(0) * 4u)));
        pp_st_f32(((_fp + 44) + (u32)(1) * 4u), pp_ld_f32((start + (u32)(1) * 4u)));
        pp_st_f32(((_fp + 44) + (u32)(2) * 4u), pp_ld_f32((start + (u32)(2) * 4u)));
        if (((pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 44) + (u32)(0) * 4u))))) != pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)))))
            {
                (x = (f32)((pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (x = (f32)(pp_ld_f32(((_fp + 44) + (u32)(0) * 4u))));
            }
        if (((pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 44) + (u32)(2) * 4u))))) != pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)))))
            {
                (z = (f32)((pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (z = (f32)(pp_ld_f32(((_fp + 44) + (u32)(2) * 4u))));
            }
        (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)(pp_f2i_s32(x))))), pp_ai((u32)(((s16)(pp_f2i_s32(z))))), pp_ai((u32)((_fp + 36))))))));
        if ((node == ((u32)((((u32)(0)))))))
            {
                return ((u32)((((u32)(0)))));
            }
        if (((pp_ld_f32((end + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((end + (u32)(0) * 4u))))) != pp_ld_f32((end + (u32)(0) * 4u)))))
            {
                (x = (f32)((pp_ld_f32((end + (u32)(0) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (x = (f32)(pp_ld_f32((end + (u32)(0) * 4u))));
            }
        if (((pp_ld_f32((end + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32((end + (u32)(2) * 4u))))) != pp_ld_f32((end + (u32)(2) * 4u)))))
            {
                (z = (f32)((pp_ld_f32((end + (u32)(2) * 4u)) - 0x1.0000000000000p+0f)));
            }
        else
            {
                (z = (f32)(pp_ld_f32((end + (u32)(2) * 4u))));
            }
        (endNode = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)(pp_f2i_s32(x))))), pp_ai((u32)(((s16)(pp_f2i_s32(z))))), pp_ai((u32)((_fp + 40))))))));
        for (; ; )
            {
                (mx = (s16)(((s16)((((s32)(pp_ld_s16((node + 4 /*QNode.x0*/)))) + ((s32)(pp_ld_s16((node + 6 /*QNode.x1*/)))))))));
                if ((((s32)(mx)) < 0))
                    {
                        (mx++);
                    }
                (mz = (s16)(((s16)((((s32)(pp_ld_s16((node + 8 /*QNode.y0*/)))) + ((s32)(pp_ld_s16((node + 10 /*QNode.y1*/)))))))));
                if ((((s32)(mz)) < 0))
                    {
                        (mz++);
                    }
                (mx = (s16)((s32)mx >> (1)));
                (mz = (s16)((s32)mz >> (1)));
                (minx = (s16)(((s16)((((((s32)(pp_ld_s16((_fp + 36)))) & 1)) ? ((s32)(mx)) : ((s32)(pp_ld_s16((node + 4 /*QNode.x0*/)))))))));
                (maxx = (s16)(((s16)((((((s32)(pp_ld_s16((_fp + 36)))) & 1)) ? ((s32)(pp_ld_s16((node + 6 /*QNode.x1*/)))) : ((s32)(mx)))))));
                (minz = (s16)(((s16)((((((s32)(pp_ld_s16((_fp + 36)))) & 2)) ? ((s32)(pp_ld_s16((node + 8 /*QNode.y0*/)))) : ((s32)(mz)))))));
                (maxz = (s16)(((s16)((((((s32)(pp_ld_s16((_fp + 36)))) & 2)) ? ((s32)(mz)) : ((s32)(pp_ld_s16((node + 10 /*QNode.y1*/)))))))));
                (off = (u32)(((u32)(pp_ld_u16(((node + 12 /*QNode.child*/) + (u32)(pp_ld_s16((_fp + 36))) * 2u))))));
                if ((((s32)(pp_ld_u8((node + 3 /*QNode.mask*/)))) & ((16 << ((s32)(pp_ld_s16((_fp + 36))))))))
                    {
                        (off = (u32)((u32)off | (u32)(((u32)(65536)))));
                    }
                if ((off != ((u32)(0))))
                    {
                        (p = (u32)(((u32)(pp_ld_u32(0x80152460u)) + (u32)(off) * 1u)));
                        (n = (u8)(pp_ld_u8((p++))));
                        pp_call_v(0x800ADCE0u, "iiii", "func_800ADCE0", 4, pp_ai((u32)(p)), pp_ai((u32)(((s32)(n)))), pp_ai((u32)((_fp + 96))), pp_ai((u32)(((u32)((-1))))));
                        for ((i = (u32)(((u32)(0)))); (i < ((u32)(n))); (i++))
                            {
                                (poly = (u32)((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((_fp + 96) + (u32)(i) * 2u))) * 24u)));
                                if (((((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == 15) || (((((s32)(pp_ld_u16((poly + 0 /*Poly.type*/)))) & 15)) == skipType)))
                                    {
                                        continue;
                                    }
                                if ((((s32)(((s16)pp_call_i(0x800AD734u, "iiiiiiiif", "input_process_controller", 9, pp_ai((u32)((_fp + 44))), pp_ai((u32)(end)), pp_ai((u32)((_fp + 68))), pp_ai((u32)(poly)), pp_ai((u32)(((u32)((_fp + 92))))), pp_ai((u32)(0)), pp_ai((u32)((_fp + 80))), pp_ai((u32)(((u32)((_fp + 0))))), pp_af((radius * radius)))))) != 0))
                                    {
                                        if (((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) < ((f32)(((s32)(minx))))) || (((f32)(((s32)(maxx)))) <= pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)))) || (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) < ((f32)(((s32)(minz)))))) || (((f32)(((s32)(maxz)))) <= pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)))))
                                            {
                                                continue;
                                            }
                                        pp_st_f32((end + (u32)(0) * 4u), pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)));
                                        pp_st_f32((end + (u32)(1) * 4u), pp_ld_f32(((_fp + 68) + (u32)(1) * 4u)));
                                        pp_st_f32((end + (u32)(2) * 4u), pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)));
                                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(mat)))));
                                        (best = (u32)(poly));
                                        (bestIdx = (u16)(pp_ld_u16((_fp + 92))));
                                    }
                            }
                    }
                if ((best != ((u32)((((u32)(0)))))))
                    {
                        if ((snap != 0))
                            {
                                if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 8192))
                                    {
                                        pp_call_v(0x800AD128u, "iiiiif", "steering_sensitivity", 6, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(end)), pp_ai((u32)((_fp + 80))), pp_ai((u32)(mat)), pp_af(0x1.f400000000000p+7f));
                                    }
                                else
                                    if ((((s32)(pp_ld_u16((best + 0 /*Poly.type*/)))) & 4096))
                                        {
                                            pp_call_v(0x800ACC18u, "iiiii", "traction_control", 5, pp_ai((u32)(((s32)(best)))), pp_ai((u32)(bestIdx)), pp_ai((u32)(end)), pp_ai((u32)((_fp + 80))), pp_ai((u32)(mat)));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(0) * 12u))));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(1) * 12u))));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((mat + (u32)(2) * 12u))));
                                        }
                            }
                        return best;
                    }
                if (((node == endNode) && (((s32)(pp_ld_s16((_fp + 36)))) == ((s32)(pp_ld_s16((_fp + 40)))))))
                    {
                        return ((u32)((((u32)(0)))));
                    }
                pp_st_f32(((_fp + 56) + (u32)(0) * 4u), (pp_ld_f32((end + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 56) + (u32)(1) * 4u), (pp_ld_f32((end + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 56) + (u32)(2) * 4u), (pp_ld_f32((end + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(2) * 4u))));
                if ((pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) < 0x0.0p+0f))
                    {
                        pp_st_f32(((_fp + 68) + (u32)(0) * 4u), ((f32)(minx)));
                        (t = (f32)((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)))) / pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)))));
                        pp_st_f32(((_fp + 68) + (u32)(1) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 68) + (u32)(2) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(2) * 4u))));
                        if (((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) == ((f32)(((s32)(minz))))) && (pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) < 0x0.0p+0f)))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(minx)) - 1))))), pp_ai((u32)(((s16)((((s32)(minz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                        if (((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) == ((f32)(((s32)(maxz))))) && (pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) < 0x0.0p+0f)))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(minx)) - 1))))), pp_ai((u32)(((s16)((((s32)(maxz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                        if (((((f32)(((s32)(minz)))) <= pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))) && (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) <= ((f32)(((s32)(maxz)))))))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(minx)) - 1))))), pp_ai((u32)(((s16)(pp_f2i_s32((((((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))) != pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))) ? (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - 0x1.0000000000000p+0f) : pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                    }
                else
                    if ((pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) > 0x0.0p+0f))
                        {
                            pp_st_f32(((_fp + 68) + (u32)(0) * 4u), ((f32)(maxx)));
                            (t = (f32)((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(0) * 4u)))) / pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)))));
                            pp_st_f32(((_fp + 68) + (u32)(1) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(1) * 4u))));
                            pp_st_f32(((_fp + 68) + (u32)(2) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(2) * 4u))));
                            if (((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) == ((f32)(((s32)(minz))))) && (pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) < 0x0.0p+0f)))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(maxx)), pp_ai((u32)(((s16)((((s32)(minz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                            if (((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) == ((f32)(((s32)(maxz))))) && (pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) < 0x0.0p+0f)))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(maxx)), pp_ai((u32)(((s16)((((s32)(maxz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                            if (((((f32)(((s32)(minz)))) <= pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))) && (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) <= ((f32)(((s32)(maxz)))))))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(maxx)), pp_ai((u32)(((s16)(pp_f2i_s32((((((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))) != pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))) ? (pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - 0x1.0000000000000p+0f) : pp_ld_f32(((_fp + 68) + (u32)(2) * 4u))))))))), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                        }
                if ((pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) < 0x0.0p+0f))
                    {
                        pp_st_f32(((_fp + 68) + (u32)(2) * 4u), ((f32)(minz)));
                        (t = (f32)((((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)))) / pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)))));
                        pp_st_f32(((_fp + 68) + (u32)(1) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 68) + (u32)(0) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(0) * 4u))));
                        if (((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) == ((f32)(((s32)(minx))))) && (pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) < 0x0.0p+0f)))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(minx)) - 1))))), pp_ai((u32)(((s16)((((s32)(minz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                        if (((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) == ((f32)(((s32)(maxx))))) && (pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) < 0x0.0p+0f)))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(maxx)) - 1))))), pp_ai((u32)(((s16)((((s32)(minz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                        if (((((f32)(((s32)(minx)))) <= pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))) && (pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) <= ((f32)(((s32)(maxx)))))))
                            {
                                (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)(pp_f2i_s32((((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))) != pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))) ? (pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - 0x1.0000000000000p+0f) : pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))))))), pp_ai((u32)(((s16)((((s32)(minz)) - 1))))), pp_ai((u32)((_fp + 36))))))));
                                goto moved;
                            }
                    }
                else
                    if ((pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)) > 0x0.0p+0f))
                        {
                            pp_st_f32(((_fp + 68) + (u32)(2) * 4u), ((f32)(maxz)));
                            (t = (f32)((((pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 44) + (u32)(2) * 4u)))) / pp_ld_f32(((_fp + 56) + (u32)(2) * 4u)))));
                            pp_st_f32(((_fp + 68) + (u32)(1) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(1) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(1) * 4u))));
                            pp_st_f32(((_fp + 68) + (u32)(0) * 4u), ((pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) * t) + pp_ld_f32(((_fp + 44) + (u32)(0) * 4u))));
                            if (((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) == ((f32)(((s32)(minx))))) && (pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) < 0x0.0p+0f)))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(minx)) - 1))))), pp_ai((u32)(maxz)), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                            if (((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) == ((f32)(((s32)(maxx))))) && (pp_ld_f32(((_fp + 56) + (u32)(0) * 4u)) < 0x0.0p+0f)))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)((((s32)(maxx)) - 1))))), pp_ai((u32)(maxz)), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                            if (((((f32)(((s32)(minx)))) <= pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))) && (pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) <= ((f32)(((s32)(maxx)))))))
                                {
                                    (node = (u32)(((u32)(pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai((u32)(pp_ld_u32(0x80124EECu))), pp_ai((u32)(((s16)(pp_f2i_s32((((((pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) < 0x0.0p+0f) && (((f32)(pp_f2i_s32(pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))) != pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))) ? (pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)) - 0x1.0000000000000p+0f) : pp_ld_f32(((_fp + 68) + (u32)(0) * 4u))))))))), pp_ai((u32)(maxz)), pp_ai((u32)((_fp + 36))))))));
                                    goto moved;
                                }
                        }
moved:
                pp_st_f32(((_fp + 44) + (u32)(0) * 4u), pp_ld_f32(((_fp + 68) + (u32)(0) * 4u)));
                pp_st_f32(((_fp + 44) + (u32)(1) * 4u), pp_ld_f32(((_fp + 68) + (u32)(1) * 4u)));
                pp_st_f32(((_fp + 44) + (u32)(2) * 4u), pp_ld_f32(((_fp + 68) + (u32)(2) * 4u)));
                if ((node == ((u32)((((u32)(0)))))))
                    {
                        return ((u32)((((u32)(0)))));
                    }
            }
    }
}

PPRet pp_thunk_input_deadzone_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_input_deadzone_apply((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (f32)a[3].v.f, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_input_deadzone_apply = { "input_deadzone_apply", 0x800ADD58u, "iiifii", 'i', 32, pp_thunk_input_deadzone_apply, 'g' };
