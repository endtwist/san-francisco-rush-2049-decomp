/* wave-2 hand fix (gamecore/wave2/world/overrides), batch 15 lane G2 (docs/112).
 *   function : buffer_swap   ROM addr : 0x800924F4   size: 1676 bytes
 *   base     : gen/buffer_swap.c (tools/port2/world/gen.py), unchanged except one address:
 *   FIX      : the player-count test before entity_spawn_init 0x8008EA10 reads s16 0x8014A108 (ROM:
 *              `lui t7, 0x8015; lh t7, -0x5EF8(t7)` at 0x80092A1C/20 = 0x8014A108, the number of players),
 *              not 0x8015A108 as the generated candidate had. Found by a designed state (model state != 0,
 *              flags without bit 0x10: the flag-0x10 block runs) in which the ROM called 0x8008EA10 on a
 *              1-player race and the candidate did not.
 */
#include "pp_rt.h"

void pp_buffer_swap(u32 v, s16 op);

/* buffer_swap @ 0x800924F4: mechanically ported by port.py */
void pp_buffer_swap(u32 v, s16 op)
{
    PP_FRAME(_fp, 48);
    {
        s16 slot;
        s32 reverse;
        s32 lucent;
        s32 hulk;
        f32 sign;
        s32 handle;
        u32 model;
        u32 car;
        (slot = (s16)(pp_ld_s16((v + 8 /*B137Visual24.slot*/))));
        if ((((s32)(op)) == 0))
            {
                if ((((s32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))) >= 0))
                    pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                pp_st_u32((v + 20 /*B137Visual24.callback*/), ((u32)(0)));
                pp_st_s16((v + 6 /*B137Visual24.object*/), ((s16)((-1))));
                return;
            }
        (reverse = (s32)((((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(1)))) != ((u32)(0)))));
        (sign = (f32)((reverse ? 0x1.0000000000000p+0f : (-0x1.0000000000000p+0f))));
        (model = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (sign * pp_ld_f32(((0x8011B4B4u + (u32)(pp_ld_u8((model + 8 /*B137Model2056.type*/))) * 12u) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), pp_ld_f32(((0x8011B4B4u + (u32)(pp_ld_u8((model + 8 /*B137Model2056.type*/))) * 12u) + (u32)(1) * 4u)));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x0.0p+0f);
        if (((((s32)(pp_ld_s16((model + 1016 /*B137Model2056.state*/)))) == 0) || (((s32)(pp_ld_s8(0x8013FECBu))) != 0)))
            {
                if ((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(16))))
                    {
                        ({ u32 _t1 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) & (u32)(((u32)((~256)))))); });
                        ({ u32 _t2 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) | (u32)(((u32)(4608))))); });
                        if ((pp_ld_s32((model + 1020 /*B137Model2056.sound*/)) == (-1)))
                            {
                                (handle = (s32)(((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(61)), pp_ai((u32)(pp_ld_s16((model + 1990 /*B137Model2056.player*/)))), pp_ai((u32)(2)), pp_ai((u32)(2))))));
                                pp_st_s32((model + 1020 /*B137Model2056.sound*/), handle);
                                ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                                pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai((u32)(handle)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af(0x1.8000000000000p-1f));
                                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                                pp_call_v(0x80091E5Cu, "if", "client_sync", 2, pp_ai((u32)(pp_ld_s32((model + 1020 /*B137Model2056.sound*/)))), pp_af(0x1.0000000000000p-1f));
                            }
                    }
                else
                    if ((!((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(4096))))))
                        {
                            pp_call_v(0x80092484u, "ii", "func_80092484", 2, pp_ai((u32)(slot)), pp_ai((u32)(((s16)(reverse)))));
                            pp_call_v(0x8008AE8Cu, "iii", "model_data_load", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                            return;
                        }
            }
        if (((((s32)(pp_ld_s16((model + 1016 /*B137Model2056.state*/)))) != 0) && (!((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(16)))))))
            {
                pp_call_v(0x8008B0D8u, "iii", "model_transform_setup", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(0)), pp_ai((u32)(15)));
                ({ u32 _t3 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) | (u32)(((u32)(4368))))); });
                pp_st_s16((v + 4 /*B137Visual24.index*/), ((s16)(0)));
                pp_st_f32((v + 16 /*B137Visual24.time*/), (pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F0u)));
                if ((pp_ld_s32((model + 1020 /*B137Model2056.sound*/)) == (-1)))
                    {
                        (handle = (s32)(((s32)pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai((u32)(61)), pp_ai((u32)(pp_ld_s16((model + 1990 /*B137Model2056.player*/)))), pp_ai((u32)(2)), pp_ai((u32)(2))))));
                        pp_st_s32((model + 1020 /*B137Model2056.sound*/), handle);
                        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                        pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai((u32)(handle)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af((-0x1.0000000000000p+1f)), pp_af(0x1.8000000000000p-1f));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                        pp_call_v(0x80091E5Cu, "if", "client_sync", 2, pp_ai((u32)(pp_ld_s32((model + 1020 /*B137Model2056.sound*/)))), pp_af(0x1.0000000000000p-1f));
                    }
            }
        if ((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(4096))))
            {
                if ((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(256))))
                    {
grow:
                        if ((pp_ld_f32((v + 16 /*B137Visual24.time*/)) < pp_ld_f32(0x801543CCu)))
                            {
                                ({ u32 _t4 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)((((f32)(pp_ld_s16((v + 4 /*B137Visual24.index*/)))) / 0x1.8000000000000p+2f)))); });
                                pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(0)))));
                                ({ u32 _t5 = (v + 4 /*B137Visual24.index*/); s16 _o = pp_ld_s16(_t5); s16 _n = (s16)(_o + 1); pp_st_s16(_t5, _n); _o; });
                                pp_st_f32((v + 16 /*B137Visual24.time*/), (pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F4u)));
                                if ((((s32)(pp_ld_s16((v + 4 /*B137Visual24.index*/)))) == 6))
                                    {
                                        ({ u32 _t6 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t6, (u32)((u32)pp_ld_u32(_t6) & (u32)(((u32)((~4352)))))); });
                                        if ((pp_ld_s32((model + 1020 /*B137Model2056.sound*/)) != (-1)))
                                            {
                                                pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((model + 1020 /*B137Model2056.sound*/)))));
                                                pp_st_s32((model + 1020 /*B137Model2056.sound*/), (-1));
                                            }
                                    }
                            }
                    }
                else
                    if ((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(512))))
                        {
                            if (((((s32)(pp_ld_s16((model + 1016 /*B137Model2056.state*/)))) != 0) && (((s32)(pp_ld_s8(0x8013FECBu))) == 0)))
                                {
                                    ({ u32 _t7 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t7, (u32)((u32)pp_ld_u32(_t7) & (u32)(((u32)((~512)))))); });
                                    ({ u32 _t8 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t8, (u32)((u32)pp_ld_u32(_t8) | (u32)(((u32)(256))))); });
                                    goto grow;
                                }
                            if ((pp_ld_f32((v + 16 /*B137Visual24.time*/)) < pp_ld_f32(0x801543CCu)))
                                {
                                    ({ u32 _t9 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) * (f32)((((f32)(pp_ld_s16((v + 4 /*B137Visual24.index*/)))) / 0x1.8000000000000p+2f)))); });
                                    pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(0)))));
                                    ({ u32 _t10 = (v + 4 /*B137Visual24.index*/); s16 _o = pp_ld_s16(_t10); s16 _n = (s16)(_o - 1); pp_st_s16(_t10, _n); _o; });
                                    pp_st_f32((v + 16 /*B137Visual24.time*/), (pp_ld_f32(0x801543CCu) + pp_ld_f32(0x801239F8u)));
                                    if ((((s32)(pp_ld_s16((v + 4 /*B137Visual24.index*/)))) == (-1)))
                                        {
                                            ({ u32 _t11 = (v + 12 /*B137Visual24.flags*/); pp_st_u32(_t11, (u32)((u32)pp_ld_u32(_t11) & (u32)(((u32)((~4624)))))); });
                                            if ((pp_ld_s32((model + 1020 /*B137Model2056.sound*/)) != (-1)))
                                                {
                                                    pp_call_v(0x80091C04u, "i", "scheduler_recv", 1, pp_ai((u32)(pp_ld_s32((model + 1020 /*B137Model2056.sound*/)))));
                                                    pp_st_s32((model + 1020 /*B137Model2056.sound*/), (-1));
                                                }
                                        }
                                }
                        }
            }
        if ((pp_ld_u32((v + 12 /*B137Visual24.flags*/)) & ((u32)(16))))
            {
                pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)(0x8011418Cu)))), pp_ai((u32)(((u32)((_fp + 12))))));
                pp_call_v(0x80090F44u, "fi", "func_80090F44", 2, pp_af((pp_ld_f32((pp_ld_u32(((0x80152818u + (u32)(slot) * 952u) + 896 /*B137Car952.pose*/)) + 20 /*B137Pose.angle*/)) * pp_ld_f32(0x801239FCu))), pp_ai((u32)(((u32)((_fp + 12))))));
                pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(((u32)((_fp + 12))))));
                if ((((s32)(pp_ld_s16(0x8014A108u))) == 1))
                    pp_call_v(0x8008EA10u, "iiii", "entity_spawn_init", 4, pp_ai((u32)(slot)), pp_ai((u32)((reverse ? 7 : 6))), pp_ai((u32)(0)), pp_ai((u32)(((u32)((_fp + 0))))));
            }
        (car = (u32)((0x80152818u + (u32)(slot) * 952u)));
        (hulk = (s32)((((pp_ld_u32((car + 232 /*B137Car952.flags*/)) & ((u32)(16)))) != ((u32)(0)))));
        (lucent = (s32)((((((s32)(pp_ld_s8(0x80140418u))) != 0)) || (((pp_ld_u32((car + 232 /*B137Car952.flags*/)) & ((u32)(8)))) != ((u32)(0))))));
        if (((s32)pp_call_i(0x8008B26Cu, "ii", "model_bounds_calc", 2, pp_ai((u32)(((!hulk) && (!pp_ld_s8((car + 863 /*B137Car952.hidden*/)))))), pp_ai((u32)(v)))))
            {
                ((s32)pp_call_i(0x8008D8D8u, "iii", "matrix_scale_apply", 3, pp_ai((u32)(v)), pp_ai((u32)((((s32)(pp_ld_s8((car + 861 /*B137Car952.quality*/)))) >= 2))), pp_ai((u32)(((s32)(pp_ld_s8((car + 860 /*B137Car952.part*/))))))));
                if (lucent)
                    ({ u32 _t12 = ((0x8012E700u + (u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/))) * 68u) + 0 /*B137Object68.flags*/); pp_st_u32(_t12, (u32)((u32)pp_ld_u32(_t12) ^ (u32)(2147483648u))); });
                else
                    ({ u32 _t13 = ((0x8012E700u + (u32)(pp_ld_s16((v + 6 /*B137Visual24.object*/))) * 68u) + 0 /*B137Object68.flags*/); pp_st_u32(_t13, (u32)((u32)pp_ld_u32(_t13) & (u32)(((u32)(2147483647))))); });
            }
    }
}

PPRet pp_thunk_buffer_swap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_buffer_swap((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_buffer_swap = { "buffer_swap", 0x800924F4u, "ii", 'v', 32, pp_thunk_buffer_swap, 'g' };
