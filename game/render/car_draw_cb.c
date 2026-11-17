/*
 * car_draw_cb — update callback of a car body's scene object (alive == 0 hides it).
 *
 * ent is the visual slot (scene object at +6, car index at +8). With alive 0 it
 * hides the object and clears the callback and object id. Otherwise it mixes the
 * body colour from four palette entries picked by the 5-bit fields at
 * car+836..842 (blended towards another palette entry once the model value at
 * +0x5F4 passes 20), steps the car's alpha (+0x360) by 25 towards 255, or
 * towards 0 while car+858 is set, and writes the colours to the object's entry
 * and to the six parts through car_parts_color_set. It then chooses the
 * texture (car_model_texture_get, or the alternate at 0x80142998 when car+863
 * is set and the debug flag 0x100 is on, or the fixed one for a hulk), shows
 * or hides the two companion scene objects (ids at +16 and +20 of the
 * player's record at 0x80139320) according to game mode, player count and
 * the car's +0x35D value, and sets or toggles the translucency flag
 * (bit 31) of the object.
 *
 * ROM: 0x80093B20 (3280 bytes)
 */
#include "pp_rt.h"

void pp_car_draw_cb(u32 ent, s16 alive);

/* drone_ai_update @ 0x80093B20 */
void pp_car_draw_cb(u32 ent, s16 alive)
{
    PP_FRAME(_fp, 24);
    {
        u32 c;
        u32 mdl;
        u32 st;
        u32 pal;
        u32 p0;
        u32 p1;
        u32 p2;
        u32 p3;
        u32 slotp;
        u32 t0p;
        s16 slot;
        s16 car;
        u32 tex0;
        s32 hidden;
        s32 m14;
        s32 m10;
        s32 v1;
        s32 id;
        s32 a3;
        u32 v0;
        u16 t;
        f32 f0;
        f32 f2;
        f32 g;
        slot = pp_ld_s16(ent + 6 * 1u);
        car = pp_ld_s16(ent + 8 * 1u);
        tex0 = pp_ld_u16(0x8012E700u + (u32)(slot * 68) * 1u + 20 * 1u);
        if (alive == 0)
            {
                if (slot >= 0)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)(s32)slot), pp_ai(1), pp_ai(15));
                    }
                pp_st_s32(ent + 20 * 1u, 0);
                pp_st_s16(ent + 6 * 1u, -1);
                return;
            }
        c = 0x80152818u + (u32)(car * 952) * 1u;
        hidden = (pp_ld_u32(c + 232 * 1u) & 16) != 0;
        mdl = 0x80139320u + (u32)(car * 64) * 1u;
        m14 = pp_ld_s32(mdl + 20 * 1u);
        m10 = pp_ld_s32(mdl + 16 * 1u);
        st = 0x8014A250u + (u32)(car * 2056) * 1u;
        if (pp_ld_u8(st + 8 * 1u) == 2)
            {
                pp_call_v(0x800930A4u, "ii", "car_exhaust_flames_update", 2, pp_ai((u32)car), pp_ai((u32)hidden));
            }
        pal = pp_ld_u32(0x8011AF90u + (u32)pp_ld_s8(0x8014978Cu) * 4u);
        p0 = pal + (u32)(((pp_ld_u16(c + 836 * 1u) & 63488) >> 11) * 4) * 1u;
        p3 = pal + (u32)(((pp_ld_u16(c + 842 * 1u) & 63488) >> 11) * 4) * 1u;
        p1 = pal + (u32)(((pp_ld_u16(c + 838 * 1u) & 63488) >> 11) * 4) * 1u;
        p2 = pal + (u32)(((pp_ld_u16(c + 840 * 1u) & 63488) >> 11) * 4) * 1u;
        pp_st_u8(_fp + 16 + 0 * 1u, (u8)((u32)(pp_ld_u8(p3 + 0 * 1u) + pp_ld_u8(p0 + 0 * 1u) + pp_ld_u8(p1 + 0 * 1u) + pp_ld_u8(p2 + 0 * 1u)) >> 2));
        pp_st_u8(_fp + 16 + 1 * 1u, (u8)((u32)(pp_ld_u8(p3 + 1 * 1u) + pp_ld_u8(p0 + 1 * 1u) + pp_ld_u8(p1 + 1 * 1u) + pp_ld_u8(p2 + 1 * 1u)) >> 2));
        pp_st_u8(_fp + 16 + 2 * 1u, (u8)((u32)(pp_ld_u8(p3 + 2 * 1u) + pp_ld_u8(p0 + 2 * 1u) + pp_ld_u8(p1 + 2 * 1u) + pp_ld_u8(p2 + 2 * 1u)) >> 2));
        f0 = pp_ld_f32(st + 1524 * 1u);
        if (2.0e1f <= f0)
            {
                f2 = (f0 - 2.0e1f) * pp_ld_f32(0x80123A60u);
                if (1.0f < f2)
                    {
                        pp_st_u32(_fp + 8, pp_ld_u32(pal + (u32)(pp_ld_s32(0x8011B468u + (u32)pp_ld_s8(0x8014978Cu) * 4u) * 4) * 1u));
                        goto have_col;
                    }
                if (0.0f < f2)
                    {
                        pp_st_u32(_fp + 12, pp_ld_u32(pal + (u32)(pp_ld_s32(0x8011B468u + (u32)pp_ld_s8(0x8014978Cu) * 4u) * 4) * 1u));
                        g = 1.0f - f2;
                        pp_st_u8(_fp + 16 + 0 * 1u, (u8)pp_f2i_u32((f32)pp_ld_u8(_fp + 16 + 0 * 1u) * g + (f32)pp_ld_u8(_fp + 12 + 0 * 1u) * f2));
                        pp_st_u8(_fp + 16 + 1 * 1u, (u8)pp_f2i_u32((f32)pp_ld_u8(_fp + 16 + 1 * 1u) * g + (f32)pp_ld_u8(_fp + 12 + 1 * 1u) * f2));
                        pp_st_u8(_fp + 16 + 2 * 1u, (u8)pp_f2i_u32((f32)pp_ld_u8(_fp + 16 + 2 * 1u) * g + (f32)pp_ld_u8(_fp + 12 + 2 * 1u) * f2));
                    }
            }
        pp_st_u8(_fp + 16 + 3 * 1u, 255);
        pp_st_u32(_fp + 8, pp_ld_u32(_fp + 16));
have_col:
        pp_st_u32(c + 848 * 1u, pp_ld_u32(c + 844 * 1u));
        pp_st_u32(c + 844 * 1u, pp_ld_u32(_fp + 8));
        pp_st_u32(_fp + 0, pp_ld_u32(0x8011ADC0u + (u32)(pp_ld_s8(0x8014978Cu) * 2) * 4u));
        pp_st_u32(_fp + 4, pp_ld_u32(0x8011ADC0u + (u32)(pp_ld_s8(0x8014978Cu) * 2 + 1) * 4u));
        if (pp_ld_s8(c + 858 * 1u) != 0)
            {
                if (pp_ld_u32(c + 864 * 1u) < 32)
                    {
                        pp_st_u32(c + 864 * 1u, 0);
                    }
                else
                    {
                        pp_st_u32(c + 864 * 1u, pp_ld_u32(c + 864 * 1u) - 25);
                    }
            }
        else
            {
                if (pp_ld_u32(c + 864 * 1u) < 225)
                    {
                        pp_st_u32(c + 864 * 1u, pp_ld_u32(c + 864 * 1u) + 25);
                    }
                else
                    {
                        pp_st_u32(c + 864 * 1u, 255);
                    }
            }
        pp_st_u8(_fp + 0 + 3 * 1u, (u8)pp_ld_u32(c + 864 * 1u));
        pp_st_u8(_fp + 4 + 3 * 1u, (u8)pp_ld_u32(c + 864 * 1u));
        if (pp_ld_s32(0x8014A110u) == 2 && car > 0)
            {
                pp_st_u8(_fp + 8 + 3 * 1u, 128);
            }
        else
            if (pp_ld_s32(0x8014A110u) == 6 && (pp_ld_u32(c + 908 * 1u) & 1))
                {
                    pp_st_u8(_fp + 8 + 3 * 1u, pp_ld_u8(c + 929 * 1u));
                    pp_st_u8(_fp + 0 + 3 * 1u, pp_ld_u8(c + 929 * 1u));
                    pp_st_u8(_fp + 4 + 3 * 1u, pp_ld_u8(c + 929 * 1u));
                }
            else
                {
                    pp_st_u8(_fp + 8 + 3 * 1u, 255);
                }
        pp_call_v(0x80092FE0u, "ii", "car_parts_color_set", 2, pp_ai((u32)car), pp_ai(_fp + 8));
        id = pp_ld_s32(mdl + 20 * 1u);
        pp_st_u32(0x8012E700u + (u32)((s16)id * 68) * 1u + 60 * 1u, pp_ld_u32(_fp + 0));
        pp_st_u32(0x8012E700u + (u32)((s16)id * 68) * 1u + 64 * 1u, pp_ld_u32(_fp + 4));
        if (hidden)
            {
                pp_st_u8(c + 863 * 1u, 0);
                if ((u16)pp_call_i(0x80092B80u, "ii", "car_model_texture_get", 2, pp_ai((u32)car), pp_ai(13)) != tex0)
                    {
                        t = (u16)pp_call_i(0x80092B80u, "ii", "car_model_texture_get", 2, pp_ai((u32)car), pp_ai(13));
                        pp_st_u16(0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u + 20 * 1u, t);
                    }
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m10), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai(15));
                (s32)pp_call_i(0x8008D8D8u, "iii", "visual_part_show_set", 3, pp_ai(ent), pp_ai(1), pp_ai((u32)(s32)pp_ld_s8(c + 860 * 1u)));
                return;
            }
        v1 = (s32)(pp_ld_u32(0x801174B4u) & 256);
        if (v1 != 0 && pp_ld_s8(0x8013FECDu) != 0 && pp_ld_s8(c + 863 * 1u) == 0)
            {
                pp_st_u16(0x80142998u, (u16)pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(0x801234A4u), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(0)));
                pp_st_u8(c + 863 * 1u, 1);
                v1 = (s32)(pp_ld_u32(0x801174B4u) & 256);
            }
        if (v1 != 0 && pp_ld_s8(0x8013FECDu) == 0 && pp_ld_s8(c + 863 * 1u) != 0)
            {
                pp_st_u8(c + 863 * 1u, 0);
            }
        if (pp_ld_s8(c + 863 * 1u) != 0)
            {
                if (tex0 != pp_ld_u16(0x80142998u))
                    {
                        pp_st_u16(0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u + 20 * 1u, pp_ld_u16(0x80142998u));
                    }
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m10), pp_ai(1), pp_ai(15));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai(15));
                (s32)pp_call_i(0x8008D8D8u, "iii", "visual_part_show_set", 3, pp_ai(ent), pp_ai((u32)(pp_ld_s8(c + 861 * 1u) >= 2)), pp_ai((u32)(s32)pp_ld_s8(c + 860 * 1u)));
                return;
            }
        if (pp_ld_u32(0x801174B4u) & 256)
            {
                return;
            }
        (s32)pp_call_i(0x8008D8D8u, "iii", "visual_part_show_set", 3, pp_ai(ent), pp_ai((u32)(pp_ld_s8(c + 861 * 1u) >= 2)), pp_ai((u32)(s32)pp_ld_s8(c + 860 * 1u)));
        if (pp_ld_s8(c + 858 * 1u) != 0)
            {
                if (pp_ld_u32(c + 864 * 1u) < 17)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai(15));
                    }
                else
                    {
                        id = pp_ld_s32(mdl + 20 * 1u);
                        pp_st_u8(_fp + 0 + 3 * 1u, (u8)pp_ld_u32(c + 864 * 1u));
                        pp_st_u8(_fp + 4 + 3 * 1u, (u8)pp_ld_u32(c + 864 * 1u));
                        pp_st_u32(0x8012E700u + (u32)((s16)id * 68) * 1u + 60 * 1u, pp_ld_u32(_fp + 0));
                        pp_st_u32(0x8012E700u + (u32)((s16)id * 68) * 1u + 64 * 1u, pp_ld_u32(_fp + 4));
                    }
            }
        else
            if ((pp_ld_s32(0x8014A110u) == 6 || pp_ld_s32(0x8014A110u) == 4) && pp_ld_s16(0x80151AD0u) >= 3)
                {
                    pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai(15));
                }
            else
                if ((pp_ld_u32(0x801174B4u) & 8126464) && pp_ld_s8(0x8013F1D8u) != 0)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai(15));
                    }
                else
                    {
                        a3 = pp_ld_s8(c + 860 * 1u);
                        if (a3 < 0 || pp_ld_s8(c + 861 * 1u) >= 2)
                            {
                                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)m14), pp_ai(0), pp_ai(15));
                            }
                        else
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m14), pp_ai(1), pp_ai((u32)(1 << a3)));
                            }
                    }
        if ((u16)pp_call_i(0x80092B80u, "ii", "car_model_texture_get", 2, pp_ai((u32)car), pp_ai(pp_ld_u8(st + 8 * 1u))) != tex0)
            {
                t = (u16)pp_call_i(0x80092B80u, "ii", "car_model_texture_get", 2, pp_ai((u32)car), pp_ai(pp_ld_u8(st + 8 * 1u)));
                pp_st_u16(0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u + 20 * 1u, t);
            }
        slotp = 0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u;
        if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s16(st + 1732 * 1u) >= 0)
            {
                ({ u32 _t1 = 0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u; pp_st_u32(_t1, pp_ld_u32(_t1) | 2147483648u); });
            }
        else
            if (pp_ld_s8(0x80140418u) != 0 || (pp_ld_u32(c + 232 * 1u) & 8))
                {
                    ({ u32 _t2 = 0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u; pp_st_u32(_t2, pp_ld_u32(_t2) ^ 2147483648u); });
                }
            else
                {
                    ({ u32 _t3 = 0x8012E700u + (u32)(pp_ld_s16(ent + 6 * 1u) * 68) * 1u; pp_st_u32(_t3, pp_ld_u32(_t3) & 2147483647); });
                }
        if (pp_ld_s8(c + 861 * 1u) != 1 || pp_ld_s16(0x80151AD0u) >= 2)
            {
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)m10), pp_ai(1), pp_ai(15));
                return;
            }
        slotp = 0x8012E700u + (u32)((s16)m10 * 68) * 1u;
        t0p = 0x8012E700u + (u32)m10 * 68 * 1u;
        t = pp_ld_u16(0x801427C0u + (u32)(s16)(car * 3 + 1) * 2u);
        a3 = pp_ld_s8(c + 860 * 1u);
        v0 = pp_ld_u32(slotp);
        if (pp_ld_u16(t0p + 20 * 1u) != t)
            {
                pp_st_u16(slotp + 20 * 1u, t);
                a3 = pp_ld_s8(c + 860 * 1u);
            }
        if ((u32)(256 << a3) & v0)
            {
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)m10), pp_ai(0), pp_ai((u32)(1 << a3)));
            }
        if (pp_ld_s8(0x80140418u) != 0 || (pp_ld_u32(c + 232 * 1u) & 8))
            {
                pp_st_u32(t0p, pp_ld_u32(t0p) ^ 2147483648u);
            }
        else
            {
                pp_st_u32(t0p, pp_ld_u32(t0p) & 2147483647);
            }
    }
}

PPRet pp_thunk_car_draw_cb(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_draw_cb(a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_draw_cb = { "car_draw_cb", 0x80093B20u, "ii", 'v', 32, pp_thunk_car_draw_cb, 'g' };
