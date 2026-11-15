/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : func_800DFBA0
 *   ROM addr : 0x800DFBA0   size: 1192 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/frontier/w10g/mode_select_input/best.c : func_800DFBA0 (attempt, whole)
 *   oracle   : PASS 58/58 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

static void pp_entity_hierarchy_update(s32 h, f32 value);
static void pp_mode_select_input(u32 state, f32 level, f32 style);
void pp_func_800DFBA0(u32 model);

static /* entity_hierarchy_update @ 0x80091F34: mechanically ported by port.py */
void pp_entity_hierarchy_update(s32 h, f32 value)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai((u32)(h)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af(value));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

static /* mode_select_input @ 0x800DFB08: mechanically ported by port.py */
void pp_mode_select_input(u32 state, f32 level, f32 style)
{
    {
        if ((level != pp_ld_f32((state + 4 /*LayerState.level*/))))
            {
                pp_st_f32((state + 4 /*LayerState.level*/), level);
                pp_call_v(0x80091E5Cu, "if", "client_sync", 2, pp_ai((u32)(pp_ld_s32((state + 0 /*LayerState.handle*/)))), pp_af(level));
            }
        if ((style != pp_ld_f32((state + 8 /*LayerState.style*/))))
            {
                pp_st_f32((state + 8 /*LayerState.style*/), style);
                pp_entity_hierarchy_update(pp_ld_s32((state + 0 /*LayerState.handle*/)), style);
            }
    }
}

/* func_800DFBA0 @ 0x800DFBA0: mechanically ported by port.py */
void pp_func_800DFBA0(u32 model)
{
    {
        s32 i;
        s32 count0 = (s32)(0);
        s32 count1 = (s32)(0);
        s32 count2 = (s32)(0);
        f32 sum0 = (f32)(0x0.0p+0f);
        f32 sum1 = (f32)(0x0.0p+0f);
        f32 sum2 = (f32)(0x0.0p+0f);
        f32 fraction;
        f32 scale;
        s16 slot = (s16)(pp_ld_s16((model + 1990 /*ModelView.index*/)));
        u32 set;
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((((s32)(pp_ld_u16(((model + 1564 /*ModelView.contact*/) + (u32)(i) * 2u)))) == 0))
                    {
                        (fraction = (f32)((((f32)(((((s32)(pp_ld_s16((model + 1880 /*ModelView.steering*/)))) >> 2)))) / 0x1.4000000000000p+7f)));
                        if ((fraction < 0x0.0p+0f))
                            (fraction = (f32)((-fraction)));
                        (fraction = (f32)(((fraction < 0x0.0p+0f) ? 0x0.0p+0f : ((fraction > 0x1.0000000000000p+0f) ? 0x1.0000000000000p+0f : fraction))));
                        (fraction = (f32)((0x1.0000000000000p+0f - (((0x1.0000000000000p+0f - fraction)) * ((0x1.0000000000000p+0f - fraction))))));
                        (count0++);
                        if ((count0 == 1))
                            (fraction = (f32)((f32)fraction / (f32)(0x1.0000000000000p+1f)));
                        else
                            (fraction = (f32)((f32)fraction / (f32)(((count0 == 2) ? 0x1.0000000000000p+2f : 0x1.0000000000000p+3f))));
                        (sum0 = (f32)((f32)sum0 + (f32)(fraction)));
                    }
                else
                    if ((((s32)(pp_ld_u16(((model + 1564 /*ModelView.contact*/) + (u32)(i) * 2u)))) == 1))
                        {
                            (fraction = (f32)((((f32)(((((s32)(pp_ld_s16((model + 1880 /*ModelView.steering*/)))) >> 2)))) / 0x1.4000000000000p+6f)));
                            (count1++);
                            if ((fraction != 0x0.0p+0f))
                                {
                                    if ((fraction < 0x0.0p+0f))
                                        (fraction = (f32)((-fraction)));
                                    (fraction = (f32)(((fraction < 0x0.0p+0f) ? 0x0.0p+0f : ((fraction > 0x1.0000000000000p+0f) ? 0x1.0000000000000p+0f : fraction))));
                                    (fraction = (f32)((0x1.0000000000000p+0f - (((0x1.0000000000000p+0f - fraction)) * ((0x1.0000000000000p+0f - fraction))))));
                                }
                            if ((fraction < pp_ld_f32(((model + 2040 /*ModelView.power*/) + (u32)(i) * 4u))))
                                (fraction = (f32)(pp_ld_f32(((model + 2040 /*ModelView.power*/) + (u32)(i) * 4u))));
                            if ((count1 == 1))
                                (fraction = (f32)((f32)fraction / (f32)(0x1.0000000000000p+1f)));
                            else
                                (fraction = (f32)((f32)fraction / (f32)(((count1 == 2) ? 0x1.0000000000000p+2f : 0x1.0000000000000p+3f))));
                            (sum1 = (f32)((f32)sum1 + (f32)(fraction)));
                        }
                    else
                        if (((((s32)(pp_ld_u16(((model + 1564 /*ModelView.contact*/) + (u32)(i) * 2u)))) == 2) || (((s32)(pp_ld_u16(((model + 1564 /*ModelView.contact*/) + (u32)(i) * 2u)))) == 3)))
                            {
                                (fraction = (f32)((((f32)(((((s32)(pp_ld_s16((model + 1880 /*ModelView.steering*/)))) >> 2)))) / 0x1.4000000000000p+6f)));
                                (count2++);
                                if ((fraction != 0x0.0p+0f))
                                    {
                                        if ((fraction < 0x0.0p+0f))
                                            (fraction = (f32)((-fraction)));
                                        (fraction = (f32)(((fraction < 0x0.0p+0f) ? 0x0.0p+0f : ((fraction > 0x1.0000000000000p+0f) ? 0x1.0000000000000p+0f : fraction))));
                                        (fraction = (f32)((0x1.0000000000000p+0f - (((0x1.0000000000000p+0f - fraction)) * ((0x1.0000000000000p+0f - fraction))))));
                                    }
                                (scale = (f32)(((count2 == 1) ? 0x1.0000000000000p+1f : ((count2 == 2) ? 0x1.0000000000000p+2f : 0x1.0000000000000p+3f))));
                                (fraction = (f32)((f32)fraction / (f32)(scale)));
                                (sum2 = (f32)((f32)sum2 + (f32)(fraction)));
                            }
            }
        if (((sum0 < sum1) && (sum2 < sum1)))
            {
                (set = (u32)((0x801406C0u + (u32)(slot) * 60u)));
                if ((pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u) + 0 /*LayerState.handle*/)) == (-1)))
                    {
                        pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u) + 0 /*LayerState.handle*/)))));
                        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u))));
                        pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(2) * 20u) + 0 /*LayerState.handle*/)))));
                        pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(2) * 20u))));
                        pp_st_s32((((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u) + 0 /*LayerState.handle*/), ((s32)pp_call_i(0x80092360u, "iiii", "frame_sync", 4, pp_ai((u32)(11)), pp_ai((u32)(pp_ld_s16((model + 1990 /*ModelView.index*/)))), pp_ai((u32)(1)), pp_ai((u32)(2)))));
                    }
                pp_mode_select_input(((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u), (sum1 * pp_ld_f32(0x80124370u)), ((((sum1 > 0x1.0000000000000p-1f) ? sum1 : 0x1.0000000000000p-1f)) - 0x1.0000000000000p-2f));
            }
        else
            if (((sum0 < sum2) && (sum1 < sum2)))
                {
                    (set = (u32)((0x801406C0u + (u32)(slot) * 60u)));
                    if ((pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u) + 0 /*LayerState.handle*/)) == (-1)))
                        {
                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u) + 0 /*LayerState.handle*/)))));
                            pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u))));
                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(2) * 20u) + 0 /*LayerState.handle*/)))));
                            pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(2) * 20u))));
                            if ((sum2 > pp_ld_f32(0x80124374u)))
                                ((s32)pp_call_i(0x80092360u, "iiii", "frame_sync", 4, pp_ai((u32)(21)), pp_ai((u32)(pp_ld_s16((model + 1990 /*ModelView.index*/)))), pp_ai((u32)(2)), pp_ai((u32)(1))));
                            pp_st_s32((((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u) + 0 /*LayerState.handle*/), ((s32)pp_call_i(0x80092360u, "iiii", "frame_sync", 4, pp_ai((u32)(20)), pp_ai((u32)(pp_ld_s16((model + 1990 /*ModelView.index*/)))), pp_ai((u32)(1)), pp_ai((u32)(2)))));
                        }
                    pp_mode_select_input(((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u), sum2, 0x1.0000000000000p+0f);
                }
            else
                {
                    (set = (u32)((0x801406C0u + (u32)(slot) * 60u)));
                    if ((pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(2) * 20u) + 0 /*LayerState.handle*/)) == (-1)))
                        {
                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u) + 0 /*LayerState.handle*/)))));
                            pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(0) * 20u))));
                            pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u) + 0 /*LayerState.handle*/)))));
                            pp_call_v(0x800D54BCu, "i", "player_conditional_call", 1, pp_ai((u32)(((set + 0 /*LayerSet.layer*/) + (u32)(1) * 20u))));
                        }
                }
    }
}

PPRet pp_thunk_func_800DFBA0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800DFBA0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DFBA0 = { "func_800DFBA0", 0x800DFBA0u, "i", 'v', 32, pp_thunk_func_800DFBA0, 'g' };
