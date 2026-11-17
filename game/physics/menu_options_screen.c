/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_options_screen
 *   ROM addr : 0x800CE358   size: 2356 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_options_screen.c (byte-matched; lock src/blob/menu_options_screen.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/menu_options_screen.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_options_screen(u32 m, u32 m1, u32 m2, u32 dir, u32 pos);

/* menu_options_screen @ 0x800CE358: mechanically ported by port.py */
void pp_menu_options_screen(u32 m, u32 m1, u32 m2, u32 dir, u32 pos)
{
    PP_FRAME(_fp, 72);
    {
        f32 mass;
        f32 scale;
        s32 beside;
        s32 behind;
        s32 flag;
        s32 k;
        s32 time;
        u32 c1;
        u32 c2;
        c1 = 0x80152818u + (u32)pp_ld_s16(m1 + 1990 /*Model.slot*/) * 952u;
        c2 = 0x80152818u + (u32)pp_ld_s16(m2 + 1990 /*Model.slot*/) * 952u;
        if (pp_ld_s16(m1 + 1990 /*Model.slot*/) >= 0 && pp_ld_s16(m2 + 1990 /*Model.slot*/) >= 0 && pp_ld_s32(0x8014A110u) != 6)
            {
                if (pp_ld_s8(c1 + 863 /*Car.unk35F*/))
                    {
                        pp_st_s8(m2 + 1600 /*Model.unk640*/, 1);
                        pp_st_s8(c1 + 863 /*Car.unk35F*/, 0);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 0 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 0 * 4u) * 0.5f);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 1 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 1 * 4u) * 0.5f);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 2 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 2 * 4u) * 0.5f);
                    }
                if (pp_ld_s8(c2 + 863 /*Car.unk35F*/))
                    {
                        pp_st_s8(m1 + 1600 /*Model.unk640*/, 1);
                        pp_st_s8(c2 + 863 /*Car.unk35F*/, 0);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 0 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 0 * 4u) * 0.5f);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 1 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 1 * 4u) * 0.5f);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 2 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 2 * 4u) * 0.5f);
                    }
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 0 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 1 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 2 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        beside = pp_ld_f32(_fp + 48 + 2 * 4u) < pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 0 * 12u + 2 * 4u) && pp_ld_f32(_fp + 48 + 2 * 4u) > pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 3 * 12u + 2 * 4u);
        behind = pp_ld_f32(_fp + 48 + 0 * 4u) < pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 0 * 12u + 0 * 4u) && pp_ld_f32(_fp + 48 + 0 * 4u) > pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 3 * 12u + 0 * 4u);
        if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s8(0x8012E67Cu + (u32)pp_ld_s8(c1 + 859 /*Car.unk35B*/) * 1u) != pp_ld_s8(0x8012E67Cu + (u32)pp_ld_s8(c2 + 859 /*Car.unk35B*/) * 1u))
            {
                if (pp_ld_s8(c1 + 900 /*Car.unk384*/) == 5 && pp_ld_s16(m2 + 1732 /*Model.unk6C4*/) == -1 && pp_ld_f32(c1 + 940 /*Car.unk3AC*/) <= (f32)0 && pp_ld_s8(c2 + 856 /*Car.unk358*/) == 0)
                    {
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 0 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 0 * 4u));
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 1 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 1 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 2 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 2 * 4u));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 60), pp_ai(m1 + 1952 /*Model.UV*/ + 0 * 12u));
                        if (pp_ld_f32(_fp + 60 + 2 * 4u) > 2.25f)
                            {
                                pp_st_f32(c1 + 940 /*Car.unk3AC*/, 0.3333333f);
                                pp_st_s8(c1 + 901 /*Car.unk385*/, (s8)(pp_ld_s8(c1 + 901 /*Car.unk385*/) - 1));
                                time = 160;
                                time = (s32)((f32)time + pp_ld_f32(m1 + 1008 /*Model.unk3F0*/) * 7.0f);
                                pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(c1), pp_ai(c2), pp_ai((u32)time));
                            }
                    }
                else
                    if (pp_ld_s8(c2 + 900 /*Car.unk384*/) == 5 && pp_ld_s16(m1 + 1732 /*Model.unk6C4*/) == -1 && pp_ld_f32(c2 + 940 /*Car.unk3AC*/) <= (f32)0 && pp_ld_s8(c1 + 856 /*Car.unk358*/) == 0)
                        {
                            if (pp_ld_f32(_fp + 48 + 2 * 4u) > 2.25f)
                                {
                                    pp_st_f32(c2 + 940 /*Car.unk3AC*/, 0.3333333f);
                                    pp_st_s8(c2 + 901 /*Car.unk385*/, (s8)(pp_ld_s8(c2 + 901 /*Car.unk385*/) - 1));
                                    time = 160;
                                    time = (s32)((f32)time + pp_ld_f32(m2 + 1008 /*Model.unk3F0*/) * 7.0f);
                                    pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(c2), pp_ai(c1), pp_ai((u32)time));
                                }
                        }
            }
        if (beside && behind)
            {
                pp_call_v(0x800CE1ECu, "iiii", "menu_load_options", 4, pp_ai(m), pp_ai(m1), pp_ai(m2), pp_ai(dir));
                return;
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 0 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 1 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 2 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 36), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        if (beside)
            {
                pp_st_f32(_fp + 0 + 2 * 4u, (f32)0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * 2.0e3f);
                if (pp_ld_f32(pos + 2 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 2 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 2 * 4u, -4.0e3f);
                            }
                    }
                else
                    if (pp_ld_f32(pos + 2 * 4u) < 0.0f)
                        {
                            if (pp_ld_f32(_fp + 0 + 2 * 4u) < 4.0e3f)
                                {
                                    pp_st_f32(_fp + 0 + 2 * 4u, 4.0e3f);
                                }
                        }
            }
        if (behind)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * 2.0e3f);
                if (pp_ld_f32(pos + 0 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, -4.0e3f);
                            }
                        if (beside)
                            {
                                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 2 * 12u + 0 * 4u));
                                k = 20000;
                                ({ u32 _t9 = _fp + 12 + 0 * 4u; pp_st_f32(_t9, pp_ld_f32(_t9) * ((f32)k * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
                                if (pp_ld_f32(_fp + 12 + 0 * 4u) < pp_ld_f32(_fp + 0 + 0 * 4u))
                                    {
                                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                                    }
                            }
                    }
                else
                    if (pp_ld_f32(pos + 0 * 4u) < 0.0f)
                        {
                            if (pp_ld_f32(_fp + 0 + 0 * 4u) < 4.0e3f)
                                {
                                    pp_st_f32(_fp + 0 + 0 * 4u, 4.0e3f);
                                }
                            if (beside)
                                {
                                    pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 1 * 12u + 0 * 4u));
                                    k = 20000;
                                    ({ u32 _t10 = _fp + 12 + 0 * 4u; pp_st_f32(_t10, pp_ld_f32(_t10) * ((f32)k * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
                                    if (pp_ld_f32(_fp + 12 + 0 * 4u) > pp_ld_f32(_fp + 0 + 0 * 4u))
                                        {
                                            pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                                        }
                                }
                        }
            }
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * 1.0e2f);
        mass = (pp_ld_f32(m1 + 1476 /*Model.mass*/) + pp_ld_f32(m2 + 1476 /*Model.mass*/)) * 0.5f;
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m1 + 1952 /*Model.UV*/ + 0 * 12u));
        scale = pp_ld_f32(m2 + 1476 /*Model.mass*/) / mass;
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) * scale);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) * scale);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) * scale);
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 0 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 1 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u));
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 2 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
        flag = pp_ld_s8(m1 + 1996 /*Model.unk7CC*/) == 2 || pp_ld_s8(m2 + 1996 /*Model.unk7CC*/) == 2;
        if (pp_ld_s8(0x8017A634u) == 1 || (pp_ld_s8(0x8017A634u) == 2 && flag) || pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(_fp + 48)) > pp_ld_f32(m1 + 1596 /*Model.unk63C*/) * 0.5f)
            {
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(m1 + 1600 /*Model.unk640*/) == 0 && pp_ld_s8(c1 + 857 /*Car.unk359*/) != 2)
                    {
                        pp_st_s8(m1 + 1600 /*Model.unk640*/, 1);
                    }
            }
        scale = pp_ld_f32(m1 + 1476 /*Model.mass*/) / mass;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * scale);
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * scale);
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * scale);
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 0 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 1 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 2 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
        if (pp_ld_s8(0x8017A634u) == 1 || (pp_ld_s8(0x8017A634u) == 2 && flag) || pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(_fp + 0)) > pp_ld_f32(m2 + 1596 /*Model.unk63C*/) * 0.5f)
            {
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(m2 + 1600 /*Model.unk640*/) == 0 && pp_ld_s8(c2 + 857 /*Car.unk359*/) != 2)
                    {
                        pp_st_s8(m2 + 1600 /*Model.unk640*/, 1);
                    }
            }
    }
}

PPRet pp_thunk_menu_options_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_options_screen(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_menu_options_screen = { "menu_options_screen", 0x800CE358u, "iiiii", 'v', 32, pp_thunk_menu_options_screen, 'g' };
