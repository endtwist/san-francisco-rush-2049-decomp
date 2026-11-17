/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : input_deadzone_apply
 *   ROM addr : 0x800ADD58   size: 3580 bytes   image: game
 *   source   : tools/port2/ui/wrap/input_deadzone_apply.c : input_deadzone_apply (attempt, slice)
 *   oracle   : PASS 30/30 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/track/). Do not edit: fix the override. */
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
        best = 0;
        pp_st_f32(_fp + 44 + 0 * 4u, pp_ld_f32(start + 0 * 4u));
        pp_st_f32(_fp + 44 + 1 * 4u, pp_ld_f32(start + 1 * 4u));
        pp_st_f32(_fp + 44 + 2 * 4u, pp_ld_f32(start + 2 * 4u));
        if (pp_ld_f32(_fp + 44 + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 44 + 0 * 4u)) != pp_ld_f32(_fp + 44 + 0 * 4u))
            {
                x = pp_ld_f32(_fp + 44 + 0 * 4u) - 1.0f;
            }
        else
            {
                x = pp_ld_f32(_fp + 44 + 0 * 4u);
            }
        if (pp_ld_f32(_fp + 44 + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 44 + 2 * 4u)) != pp_ld_f32(_fp + 44 + 2 * 4u))
            {
                z = pp_ld_f32(_fp + 44 + 2 * 4u) - 1.0f;
            }
        else
            {
                z = pp_ld_f32(_fp + 44 + 2 * 4u);
            }
        node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s16)pp_f2i_s32(z)), pp_ai(_fp + 36));
        if (node == 0)
            {
                return 0;
            }
        if (pp_ld_f32(end + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(end + 0 * 4u)) != pp_ld_f32(end + 0 * 4u))
            {
                x = pp_ld_f32(end + 0 * 4u) - 1.0f;
            }
        else
            {
                x = pp_ld_f32(end + 0 * 4u);
            }
        if (pp_ld_f32(end + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(end + 2 * 4u)) != pp_ld_f32(end + 2 * 4u))
            {
                z = pp_ld_f32(end + 2 * 4u) - 1.0f;
            }
        else
            {
                z = pp_ld_f32(end + 2 * 4u);
            }
        endNode = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)pp_f2i_s32(x)), pp_ai((u32)(s16)pp_f2i_s32(z)), pp_ai(_fp + 40));
        for (; ; )
            {
                mx = (s16)(pp_ld_s16(node + 4 /*QNode.x0*/) + pp_ld_s16(node + 6 /*QNode.x1*/));
                if (mx < 0)
                    {
                        mx++;
                    }
                mz = (s16)(pp_ld_s16(node + 8 /*QNode.y0*/) + pp_ld_s16(node + 10 /*QNode.y1*/));
                if (mz < 0)
                    {
                        mz++;
                    }
                mx = (s16)(mx >> 1);
                mz = (s16)(mz >> 1);
                minx = (s16)((pp_ld_s16(_fp + 36) & 1) ? (s32)mx : (s32)pp_ld_s16(node + 4 /*QNode.x0*/));
                maxx = (s16)((pp_ld_s16(_fp + 36) & 1) ? (s32)pp_ld_s16(node + 6 /*QNode.x1*/) : (s32)mx);
                minz = (s16)((pp_ld_s16(_fp + 36) & 2) ? (s32)pp_ld_s16(node + 8 /*QNode.y0*/) : (s32)mz);
                maxz = (s16)((pp_ld_s16(_fp + 36) & 2) ? (s32)mz : (s32)pp_ld_s16(node + 10 /*QNode.y1*/));
                off = pp_ld_u16(node + 12 /*QNode.child*/ + (u32)pp_ld_s16(_fp + 36) * 2u);
                if (pp_ld_u8(node + 3 /*QNode.mask*/) & (16 << pp_ld_s16(_fp + 36)))
                    {
                        off = off | 65536;
                    }
                if (off != 0)
                    {
                        p = pp_ld_u32(0x80152460u) + off * 1u;
                        n = pp_ld_u8(p++);
                        pp_call_v(0x800ADCE0u, "iiii", "func_800ADCE0", 4, pp_ai(p), pp_ai((u32)(s32)n), pp_ai(_fp + 96), pp_ai((u32)-1));
                        for (i = 0; i < n; i++)
                            {
                                poly = pp_ld_u32(0x801497F8u) + pp_ld_u16(_fp + 96 + i * 2u) * 24u;
                                if ((pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == 15 || (pp_ld_u16(poly + 0 /*Poly.type*/) & 15) == skipType)
                                    {
                                        continue;
                                    }
                                if ((s16)pp_call_i(0x800AD734u, "iiiiiiiif", "input_process_controller", 9, pp_ai(_fp + 44), pp_ai(end), pp_ai(_fp + 68), pp_ai(poly), pp_ai(_fp + 92), pp_ai(0), pp_ai(_fp + 80), pp_ai(_fp + 0), pp_af(radius * radius)) != 0)
                                    {
                                        if (pp_ld_f32(_fp + 68 + 0 * 4u) < (f32)(s32)minx || (f32)(s32)maxx <= pp_ld_f32(_fp + 68 + 0 * 4u) || pp_ld_f32(_fp + 68 + 2 * 4u) < (f32)(s32)minz || (f32)(s32)maxz <= pp_ld_f32(_fp + 68 + 2 * 4u))
                                            {
                                                continue;
                                            }
                                        pp_st_f32(end + 0 * 4u, pp_ld_f32(_fp + 68 + 0 * 4u));
                                        pp_st_f32(end + 1 * 4u, pp_ld_f32(_fp + 68 + 1 * 4u));
                                        pp_st_f32(end + 2 * 4u, pp_ld_f32(_fp + 68 + 2 * 4u));
                                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(_fp + 0), pp_ai(mat));
                                        best = poly;
                                        bestIdx = pp_ld_u16(_fp + 92);
                                    }
                            }
                    }
                if (best != 0)
                    {
                        if (snap != 0)
                            {
                                if (pp_ld_u16(best + 0 /*Poly.type*/) & 8192)
                                    {
                                        pp_call_v(0x800AD128u, "iiiiif", "steering_sensitivity", 6, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(end), pp_ai(_fp + 80), pp_ai(mat), pp_af(2.5e2f));
                                    }
                                else
                                    if (pp_ld_u16(best + 0 /*Poly.type*/) & 4096)
                                        {
                                            pp_call_v(0x800ACC18u, "iiiii", "traction_control", 5, pp_ai((u32)(s32)best), pp_ai(bestIdx), pp_ai(end), pp_ai(_fp + 80), pp_ai(mat));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(mat + 0 * 12u));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(mat + 1 * 12u));
                                            pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai(mat + 2 * 12u));
                                        }
                            }
                        return best;
                    }
                if (node == endNode && pp_ld_s16(_fp + 36) == pp_ld_s16(_fp + 40))
                    {
                        return 0;
                    }
                pp_st_f32(_fp + 56 + 0 * 4u, pp_ld_f32(end + 0 * 4u) - pp_ld_f32(_fp + 44 + 0 * 4u));
                pp_st_f32(_fp + 56 + 1 * 4u, pp_ld_f32(end + 1 * 4u) - pp_ld_f32(_fp + 44 + 1 * 4u));
                pp_st_f32(_fp + 56 + 2 * 4u, pp_ld_f32(end + 2 * 4u) - pp_ld_f32(_fp + 44 + 2 * 4u));
                if (pp_ld_f32(_fp + 56 + 0 * 4u) < 0.0f)
                    {
                        pp_st_f32(_fp + 68 + 0 * 4u, (f32)minx);
                        t = (pp_ld_f32(_fp + 68 + 0 * 4u) - pp_ld_f32(_fp + 44 + 0 * 4u)) / pp_ld_f32(_fp + 56 + 0 * 4u);
                        pp_st_f32(_fp + 68 + 1 * 4u, pp_ld_f32(_fp + 56 + 1 * 4u) * t + pp_ld_f32(_fp + 44 + 1 * 4u));
                        pp_st_f32(_fp + 68 + 2 * 4u, pp_ld_f32(_fp + 56 + 2 * 4u) * t + pp_ld_f32(_fp + 44 + 2 * 4u));
                        if (pp_ld_f32(_fp + 68 + 2 * 4u) == (f32)(s32)minz && pp_ld_f32(_fp + 56 + 2 * 4u) < 0.0f)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(minx - 1)), pp_ai((u32)(s16)(minz - 1)), pp_ai(_fp + 36));
                                goto moved;
                            }
                        if (pp_ld_f32(_fp + 68 + 2 * 4u) == (f32)(s32)maxz && pp_ld_f32(_fp + 56 + 2 * 4u) < 0.0f)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(minx - 1)), pp_ai((u32)(s16)(maxz - 1)), pp_ai(_fp + 36));
                                goto moved;
                            }
                        if ((f32)(s32)minz <= pp_ld_f32(_fp + 68 + 2 * 4u) && pp_ld_f32(_fp + 68 + 2 * 4u) <= (f32)(s32)maxz)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(minx - 1)), pp_ai((u32)(s16)pp_f2i_s32(pp_ld_f32(_fp + 68 + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 68 + 2 * 4u)) != pp_ld_f32(_fp + 68 + 2 * 4u) ? pp_ld_f32(_fp + 68 + 2 * 4u) - 1.0f : pp_ld_f32(_fp + 68 + 2 * 4u))), pp_ai(_fp + 36));
                                goto moved;
                            }
                    }
                else
                    if (pp_ld_f32(_fp + 56 + 0 * 4u) > 0.0f)
                        {
                            pp_st_f32(_fp + 68 + 0 * 4u, (f32)maxx);
                            t = (pp_ld_f32(_fp + 68 + 0 * 4u) - pp_ld_f32(_fp + 44 + 0 * 4u)) / pp_ld_f32(_fp + 56 + 0 * 4u);
                            pp_st_f32(_fp + 68 + 1 * 4u, pp_ld_f32(_fp + 56 + 1 * 4u) * t + pp_ld_f32(_fp + 44 + 1 * 4u));
                            pp_st_f32(_fp + 68 + 2 * 4u, pp_ld_f32(_fp + 56 + 2 * 4u) * t + pp_ld_f32(_fp + 44 + 2 * 4u));
                            if (pp_ld_f32(_fp + 68 + 2 * 4u) == (f32)(s32)minz && pp_ld_f32(_fp + 56 + 2 * 4u) < 0.0f)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)maxx), pp_ai((u32)(s16)(minz - 1)), pp_ai(_fp + 36));
                                    goto moved;
                                }
                            if (pp_ld_f32(_fp + 68 + 2 * 4u) == (f32)(s32)maxz && pp_ld_f32(_fp + 56 + 2 * 4u) < 0.0f)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)maxx), pp_ai((u32)(s16)(maxz - 1)), pp_ai(_fp + 36));
                                    goto moved;
                                }
                            if ((f32)(s32)minz <= pp_ld_f32(_fp + 68 + 2 * 4u) && pp_ld_f32(_fp + 68 + 2 * 4u) <= (f32)(s32)maxz)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)maxx), pp_ai((u32)(s16)pp_f2i_s32(pp_ld_f32(_fp + 68 + 2 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 68 + 2 * 4u)) != pp_ld_f32(_fp + 68 + 2 * 4u) ? pp_ld_f32(_fp + 68 + 2 * 4u) - 1.0f : pp_ld_f32(_fp + 68 + 2 * 4u))), pp_ai(_fp + 36));
                                    goto moved;
                                }
                        }
                if (pp_ld_f32(_fp + 56 + 2 * 4u) < 0.0f)
                    {
                        pp_st_f32(_fp + 68 + 2 * 4u, (f32)minz);
                        t = (pp_ld_f32(_fp + 68 + 2 * 4u) - pp_ld_f32(_fp + 44 + 2 * 4u)) / pp_ld_f32(_fp + 56 + 2 * 4u);
                        pp_st_f32(_fp + 68 + 1 * 4u, pp_ld_f32(_fp + 56 + 1 * 4u) * t + pp_ld_f32(_fp + 44 + 1 * 4u));
                        pp_st_f32(_fp + 68 + 0 * 4u, pp_ld_f32(_fp + 56 + 0 * 4u) * t + pp_ld_f32(_fp + 44 + 0 * 4u));
                        if (pp_ld_f32(_fp + 68 + 0 * 4u) == (f32)(s32)minx && pp_ld_f32(_fp + 56 + 0 * 4u) < 0.0f)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(minx - 1)), pp_ai((u32)(s16)(minz - 1)), pp_ai(_fp + 36));
                                goto moved;
                            }
                        if (pp_ld_f32(_fp + 68 + 0 * 4u) == (f32)(s32)maxx && pp_ld_f32(_fp + 56 + 0 * 4u) < 0.0f)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(maxx - 1)), pp_ai((u32)(s16)(minz - 1)), pp_ai(_fp + 36));
                                goto moved;
                            }
                        if ((f32)(s32)minx <= pp_ld_f32(_fp + 68 + 0 * 4u) && pp_ld_f32(_fp + 68 + 0 * 4u) <= (f32)(s32)maxx)
                            {
                                node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)pp_f2i_s32(pp_ld_f32(_fp + 68 + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 68 + 0 * 4u)) != pp_ld_f32(_fp + 68 + 0 * 4u) ? pp_ld_f32(_fp + 68 + 0 * 4u) - 1.0f : pp_ld_f32(_fp + 68 + 0 * 4u))), pp_ai((u32)(s16)(minz - 1)), pp_ai(_fp + 36));
                                goto moved;
                            }
                    }
                else
                    if (pp_ld_f32(_fp + 56 + 2 * 4u) > 0.0f)
                        {
                            pp_st_f32(_fp + 68 + 2 * 4u, (f32)maxz);
                            t = (pp_ld_f32(_fp + 68 + 2 * 4u) - pp_ld_f32(_fp + 44 + 2 * 4u)) / pp_ld_f32(_fp + 56 + 2 * 4u);
                            pp_st_f32(_fp + 68 + 1 * 4u, pp_ld_f32(_fp + 56 + 1 * 4u) * t + pp_ld_f32(_fp + 44 + 1 * 4u));
                            pp_st_f32(_fp + 68 + 0 * 4u, pp_ld_f32(_fp + 56 + 0 * 4u) * t + pp_ld_f32(_fp + 44 + 0 * 4u));
                            if (pp_ld_f32(_fp + 68 + 0 * 4u) == (f32)(s32)minx && pp_ld_f32(_fp + 56 + 0 * 4u) < 0.0f)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(minx - 1)), pp_ai((u32)maxz), pp_ai(_fp + 36));
                                    goto moved;
                                }
                            if (pp_ld_f32(_fp + 68 + 0 * 4u) == (f32)(s32)maxx && pp_ld_f32(_fp + 56 + 0 * 4u) < 0.0f)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)(maxx - 1)), pp_ai((u32)maxz), pp_ai(_fp + 36));
                                    goto moved;
                                }
                            if ((f32)(s32)minx <= pp_ld_f32(_fp + 68 + 0 * 4u) && pp_ld_f32(_fp + 68 + 0 * 4u) <= (f32)(s32)maxx)
                                {
                                    node = pp_call_i(0x800ACA9Cu, "iiii", "handbrake_apply", 4, pp_ai(pp_ld_u32(0x80124EECu)), pp_ai((u32)(s16)pp_f2i_s32(pp_ld_f32(_fp + 68 + 0 * 4u) < 0.0f && (f32)pp_f2i_s32(pp_ld_f32(_fp + 68 + 0 * 4u)) != pp_ld_f32(_fp + 68 + 0 * 4u) ? pp_ld_f32(_fp + 68 + 0 * 4u) - 1.0f : pp_ld_f32(_fp + 68 + 0 * 4u))), pp_ai((u32)maxz), pp_ai(_fp + 36));
                                    goto moved;
                                }
                        }
moved:
                pp_st_f32(_fp + 44 + 0 * 4u, pp_ld_f32(_fp + 68 + 0 * 4u));
                pp_st_f32(_fp + 44 + 1 * 4u, pp_ld_f32(_fp + 68 + 1 * 4u));
                pp_st_f32(_fp + 44 + 2 * 4u, pp_ld_f32(_fp + 68 + 2 * 4u));
                if (node == 0)
                    {
                        return 0;
                    }
            }
    }
}

PPRet pp_thunk_input_deadzone_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_input_deadzone_apply(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_input_deadzone_apply = { "input_deadzone_apply", 0x800ADD58u, "iiifii", 'i', 32, pp_thunk_input_deadzone_apply, 'g' };
