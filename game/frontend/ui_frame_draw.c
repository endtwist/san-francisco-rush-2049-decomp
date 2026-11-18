/*
 * ui_frame_draw — the per-frame draw driver.
 *
 * Resets the draw state, then for each view renders the scene (render_view) and the screen objects, switching the 2D flags, palette, clip rectangle and fade (ui_fade_apply)
 * around textured and filled rectangles, and finally draws the sprite slots of the HUD blit table.
 *
 * ROM: 0x800A04C4 (2720 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_ui_frame_draw(s32 arg0);

void pp_ui_frame_draw(s32 arg0)
{
    {
        s32 i;
        ST(g_track_render.last_palette_table, 0);
        ST(arr_8017A510, 4, ortho, -1);
        ST(gfx_state.last_texture, 0);
        {
            u32 _g = ({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)(131072 | 262144) & ((1 << 24) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        ST(g_track_render.lookat_count, 0);
        if (pp_ld_s16(0x80140618u) >= 0)
            {
                switch ((s32)pp_ld_s16(0x80140618u))
                    {
                        case 0:
                            {
                                {
                                    u32 _g = ({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t4 = 0x801497C8u; u32 _o = pp_ld_u32(_t4); u32 _n = _o + 8; pp_st_u32(_t4, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                        case 1:
                            {
                                {
                                    u32 _g = ({ u32 _t5 = 0x801497C8u; u32 _o = pp_ld_u32(_t5); u32 _n = _o + 8; pp_st_u32(_t5, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 1 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t6 = 0x801497C8u; u32 _o = pp_ld_u32(_t6); u32 _n = _o + 8; pp_st_u32(_t6, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t7 = 0x801497C8u; u32 _o = pp_ld_u32(_t7); u32 _n = _o + 8; pp_st_u32(_t7, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                        case 2:
                            {
                                {
                                    u32 _g = ({ u32 _t8 = 0x801497C8u; u32 _o = pp_ld_u32(_t8); u32 _n = _o + 8; pp_st_u32(_t8, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((219 & (u32)((1 << 8) - 1)) << 24) | ((2 & (u32)((1 << 8) - 1)) << 16) | ((0 & (u32)((1 << 16) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 2 * 24);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t9 = 0x801497C8u; u32 _o = pp_ld_u32(_t9); u32 _n = _o + 8; pp_st_u32(_t9, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(1 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 0 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t10 = 0x801497C8u; u32 _o = pp_ld_u32(_t10); u32 _n = _o + 8; pp_st_u32(_t10, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(2 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 8 /*.l*/ + 1 * 16u);
                                }
                                ;
                                {
                                    u32 _g = ({ u32 _t11 = 0x801497C8u; u32 _o = pp_ld_u32(_t11); u32 _n = _o + 8; pp_st_u32(_t11, _n); _o; });
                                    pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((220 & (u32)((1 << 8) - 1)) << 24) | ((pp_div_u32(16u - 1, 8) & ((1 << 5) - 1)) << 19) | (((u32)pp_div_s32(3 * 24 + 24, 8) & ((1 << 8) - 1)) << 8) | ((10 & (u32)((1 << 8) - 1)) << 0));
                                    pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, pp_ld_u32(0x801406B8u) + 0 /*.a*/);
                                }
                                ;
                            }
                        ;
                        break;
                    }
            }
        pp_st_u32(0x80161434u, 0x80161498u + (u32)LD(frameidx) * 51200u);
        for (i = 0; i < LD(nviews); i++)
            {
                render_view(i, 0x80150B70u + (u32)i * 152u);
            }
        {
            u32 _g = ({ u32 _t12 = 0x801497C8u; u32 _o = pp_ld_u32(_t12); u32 _n = _o + 8; pp_st_u32(_t12, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((217 & (u32)((1 << 8) - 1)) << 24) | ((~(u32)65536 & ((1 << 24) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        {
            u32 _g = ({ u32 _t13 = 0x801497C8u; u32 _o = pp_ld_u32(_t13); u32 _n = _o + 8; pp_st_u32(_t13, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, (231 & (u32)((1 << 8) - 1)) << 24);
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0);
        }
        ;
        {
            u32 _g = ({ u32 _t14 = 0x801497C8u; u32 _o = pp_ld_u32(_t14); u32 _n = _o + 8; pp_st_u32(_t14, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((237 & (u32)((1 << 8) - 1)) << 24) | (((u32)pp_f2i_s32((f32)0 * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)0 * 4.0f) & ((1 << 12) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, ((0 & (u32)((1 << 2) - 1)) << 24) | (((u32)pp_f2i_s32((f32)LD(g_video.width) * 4.0f) & ((1 << 12) - 1)) << 12) | (((u32)pp_f2i_s32((f32)LD(g_video.height) * 4.0f) & ((1 << 12) - 1)) << 0));
        }
        ;
        {
            u32 _g = ({ u32 _t15 = 0x801497C8u; u32 _o = pp_ld_u32(_t15); u32 _n = _o + 8; pp_st_u32(_t15, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((226 & (u32)((1 << 8) - 1)) << 24) | (((32 - 2 - 1) & (u32)((1 << 8) - 1)) << 8) | (((1 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 2);
        }
        ;
        {
            u32 _g = ({ u32 _t16 = 0x801497C8u; u32 _o = pp_ld_u32(_t16); u32 _n = _o + 8; pp_st_u32(_t16, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 20 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 20);
        }
        ;
        {
            u32 _g = ({ u32 _t17 = 0x801497C8u; u32 _o = pp_ld_u32(_t17); u32 _n = _o + 8; pp_st_u32(_t17, _n); _o; });
            pp_st_u32(_g + 0 /*.words*/ + 0 /*.w0*/, ((227 & (u32)((1 << 8) - 1)) << 24) | (((32 - 12 - 2) & (u32)((1 << 8) - 1)) << 8) | (((2 - 1) & (u32)((1 << 8) - 1)) << 0));
            pp_st_u32(_g + 0 /*.words*/ + 4 /*.w1*/, 0 << 12);
        }
        ;
        if (arg0 != 0)
            {
                return;
            }
        if (LD(g_video.height) > 240)
            {
                ui_draw_flags_set(32768);
            }
        for (i = 0; i < pp_ld_s32(0x801613ACu); i++)
            {
                u32 e;
                u32 tex;
                u32 pal;
                s32 h;
                s32 sw;
                s32 th;
                s32 lines;
                s32 x;
                s32 y;
                s32 tile;
                s32 t;
                s32 next;
                s32 flip;
                s32 x1;
                e = 0x80140BF0u + (u32)i * 32u;
                tile = 0;
                tex = LDR(battle_rules_x, e, tex);
                if (LDR(battle_rules_x, e, hidden))
                    {
                        continue;
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 128)
                    {
                        if (LDR(battle_rules_x, e, tex) != 0)
                            {
                                pp_call_v(LDR(battle_rules_x, e, tex), "i", "indirect", 1, pp_ai(LDR(battle_rules_x, e, pal)));
                            }
                        continue;
                    }
                if (LDR(battle_rules_x, e, mode) != 0)
                    {
                        ui_prim_depth_set(LDR(battle_rules_x, e, mode));
                    }
                else
                    {
                        ui_draw_flags_clear(16);
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 4)
                    {
                        ui_draw_flags_set(4);
                    }
                else
                    {
                        ui_draw_flags_clear(4);
                    }
                if (LDR(battle_rules_x, e, w) == 0 || LDR(battle_rules_x, e, h) == 0)
                    {
                        continue;
                    }
                if (tex == 0)
                    {
                        if (LDR(battle_rules_x, e, color) == 255)
                            {
                                ui_draw_flags_clear(32);
                            }
                        else
                            {
                                ui_fade_apply(LDR(battle_rules_x, e, color));
                            }
                        x = LDR(battle_rules_x, e, x);
                        y = LDR(battle_rules_x, e, y);
                        flip = LDR(battle_rules_x, e, x) + LDR(battle_rules_x, e, w);
                        lines = LDR(battle_rules_x, e, y) + LDR(battle_rules_x, e, h);
                        ui_clip_rect_set(x, y, flip - 1, lines - 1);
                        ui_fill_rect(x, y, flip, lines, LDR(battle_rules_x, e, pal));
                        continue;
                    }
                x = LDR(battle_rules_x, e, x);
                y = LDR(battle_rules_x, e, y);
                lines = LDR(battle_rules_x, e, h);
                if (LD(g_video.height) > 240)
                    {
                        lines = lines + lines;
                    }
                ui_clip_rect_set(x, y, x + LDR(battle_rules_x, e, w) - 1, y + lines - 1);
                sw = LDR(battle_rules_x, e, s1) - LDR(battle_rules_x, e, s0) + 1;
                th = LDR(battle_rules_x, e, t1) - LDR(battle_rules_x, e, t0) + 1;
                flip = pp_ld_u16(tex + 16 /*.width*/);
                lines = pp_ld_u16(0x8011ED0Cu + (u32)(flip >> ((4 - pp_ld_u8(tex + 20 /*.siz*/)) & 31)) * 2u);
                if (pp_ld_u8(tex + 21 /*.fmt*/) == 2 || pp_ld_u8(tex + 21 /*.fmt*/) == 5)
                    {
                        lines = lines >> 1;
                    }
                if (lines < 2 || ((15 >> (pp_ld_u8(tex + 20 /*.siz*/) & 31)) & flip))
                    {
                        tile = 1;
                        if (pp_ld_u8(tex + 20 /*.siz*/) == 0)
                            {
                                lines = pp_div_s32(4096, pp_ld_u16(tex + 16 /*.width*/));
                            }
                        else
                            if (pp_ld_u8(tex + 20 /*.siz*/) == 1 || pp_ld_u8(tex + 20 /*.siz*/) == 2)
                                {
                                    lines = pp_div_s32(2048, pp_ld_u16(tex + 16 /*.width*/));
                                }
                            else
                                {
                                    lines = pp_div_s32(1024, pp_ld_u16(tex + 16 /*.width*/));
                                }
                    }
                flip = 0;
                if (pp_ld_u8(e + 21 /*.flags*/) & 8)
                    {
                        ui_draw_flags_clear(8);
                    }
                else
                    {
                        flip = 1;
                        ui_draw_flags_set(8);
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 1)
                    {
                        ui_draw_flags_set(1);
                    }
                if (LDR(battle_rules_x, e, color) == 255)
                    {
                        ui_draw_flags_clear(32);
                    }
                else
                    {
                        ui_fade_apply(LDR(battle_rules_x, e, color));
                    }
                if (LDR(battle_rules_x, e, pal) != 0)
                    {
                        pal = LDR(battle_rules_x, e, pal);
                        ui_palette_set(pp_ld_s32(pal + 20 /*.table*/), (s32)pp_ld_u8(tex + 21 /*.fmt*/), (s32)pp_ld_u8(tex + 20 /*.siz*/), 0);
                    }
                else
                    if (pp_ld_s16(tex + 22 /*.palette*/) >= 0)
                        {
                            pal = LD(arr_80138670, LDR(battle_rules_x, e, model) >> 10, pal) + (u32)pp_ld_s16(tex + 22 /*.palette*/) * 24u;
                            ui_palette_set(pp_ld_s32(pal + 20 /*.table*/), (s32)pp_ld_u8(tex + 21 /*.fmt*/), (s32)pp_ld_u8(tex + 20 /*.siz*/), 0);
                        }
                    else
                        if (pp_ld_u8(tex + 21 /*.fmt*/) == 3)
                            {
                                pp_st_u8(0x8011ED08u + 3 * 1u, LDR(battle_rules_x, e, color));
                                ui_palette_set(0x8011ED08u, (s32)pp_ld_u8(tex + 21 /*.fmt*/), (s32)pp_ld_u8(tex + 20 /*.siz*/), 0);
                            }
                        else
                            if (pp_ld_u8(tex + 21 /*.fmt*/) != 0)
                                {
                                    if (LD(arr_80138670, LDR(battle_rules_x, e, model) >> 10, count) != 0)
                                        {
                                            pal = LD(arr_80138670, LDR(battle_rules_x, e, model) >> 10, pal);
                                            ui_palette_set(pp_ld_s32(pal + 20 /*.table*/), (s32)pp_ld_u8(tex + 21 /*.fmt*/), (s32)pp_ld_u8(tex + 20 /*.siz*/), 0);
                                        }
                                }
                if (LDR(battle_rules_x, e, t1) >= pp_ld_u16(tex + 18 /*.height*/))
                    {
                        STR(battle_rules_x, e, t1, (s16)(pp_ld_u16(tex + 18 /*.height*/) - 1));
                    }
                if (LDR(battle_rules_x, e, t0) < 0)
                    {
                        t = 0;
                    }
                else
                    {
                        t = LDR(battle_rules_x, e, t0);
                    }
                if (th < lines)
                    {
                        lines = th;
                    }
                if (flip)
                    {
                        while (t < LDR(battle_rules_x, e, t1))
                            {
                                if (LDR(battle_rules_x, e, t1) < t + lines)
                                    {
                                        lines = LDR(battle_rules_x, e, t1) - t + 1;
                                    }
                                tex_image_load_emit(pp_ld_u32(tex + 24 /*.image*/), pp_ld_u8(tex + 21 /*.fmt*/), pp_ld_u8(tex + 20 /*.siz*/), pp_ld_u16(tex + 16 /*.width*/), pp_ld_u16(tex + 18 /*.height*/), 0, (u16)(pp_ld_u16(tex + 18 /*.height*/) - (t + lines)), (u16)(sw - 1), (u16)(pp_ld_u16(tex + 18 /*.height*/) - t - 1), 0, tile);
                                draw_tex_rect(x, y, x + sw - 1, y + lines - 1, (s32)LDR(battle_rules_x, e, s0), pp_ld_u16(tex + 18 /*.height*/) - t - lines);
                                if (LD(g_video.height) > 240)
                                    {
                                        y = y + lines;
                                    }
                                t = t + lines;
                                y = y + lines;
                            }
                    }
                else
                    {
                        while (t < LDR(battle_rules_x, e, t1))
                            {
                                if (LDR(battle_rules_x, e, t1) < t + lines)
                                    {
                                        lines = LDR(battle_rules_x, e, t1) - t + 1;
                                    }
                                tex_image_load_emit(pp_ld_u32(tex + 24 /*.image*/), pp_ld_u8(tex + 21 /*.fmt*/), pp_ld_u8(tex + 20 /*.siz*/), pp_ld_u16(tex + 16 /*.width*/), pp_ld_u16(tex + 18 /*.height*/), 0, (u16)t, (u16)(sw - 1), (u16)(t + lines - 1), 0, tile);
                                draw_tex_rect(x, y, x + sw - 1, y + lines - 1, (s32)LDR(battle_rules_x, e, s0), t);
                                if (LD(g_video.height) > 240)
                                    {
                                        y = y + lines;
                                    }
                                t = t + lines;
                                y = y + lines;
                            }
                    }
                if (pp_ld_u8(e + 21 /*.flags*/) & 1)
                    {
                        ui_draw_flags_clear(1);
                    }
            }
    }
}

PPRet pp_thunk_ui_frame_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_frame_draw((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_frame_draw = { "ui_frame_draw", 0x800A04C4u, "i", 'v', 32, pp_thunk_ui_frame_draw, 'g' };
