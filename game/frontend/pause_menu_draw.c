/*
 * pause_menu_draw — draw callback of the pause menu page.
 *
 * Shows the blit (hide byte cleared, UpdateBlit) and, with fonts selected under the text lock, draws the menu rows at the panel position (0x80117280, 0x80117282) with the selected row in a different colour.
 *
 * ROM: 0x8010B7FC (460 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_pause_menu_draw(u32 arg0);

s32 pp_pause_menu_draw(u32 arg0)
{
    {
        s16 temp_s6;
        s32 var_s4;
        s32 var_a0;
        s32 var_s1;
        s32 var_s2;
        s8 var_v1;
        u32 temp_s0;
        var_v1 = pp_ld_s8(arg0 + 26 * 1u);
        if (var_v1 != 0)
            {
                pp_st_s8(arg0 + 26 * 1u, 0);
                UpdateBlit(arg0);
                var_v1 = pp_ld_s8(arg0 + 26 * 1u);
            }
        if (var_v1 != 0)
            {
            }
        else
            {
                text_depth_set((f32)0);
                rom_osRecvMesg(0x801461D0u, 0, 1);
                text_font_set(13);
                rom_osSendMesg(0x801461D0u, 0, 0);
                temp_s6 = LD(pause_panel.anchor_x);
                var_s4 = text_line_height() * 2 + LD(pause_panel.anchor_y);
                rom_osRecvMesg(0x801461D0u, 0, 1);
                text_font_set(10);
                rom_osSendMesg(0x801461D0u, 0, 0);
                var_s1 = 0;
                var_s2 = 0;
                do
                    {
                        var_a0 = 1;
                        if (var_s1 == pp_ld_s32(0x80149D98u))
                            {
                                var_a0 = 22;
                            }
                        text_color_set(var_a0);
                        temp_s0 = pp_ld_u32((u32)(pp_ld_s32(0x8017A4F0u) + pp_ld_u16(LD(menu_assets.header) + 112 * 1u) * 4 + var_s2) + 4 * 1u);
                        text_draw((s16)((u32)temp_s6 - ((u32)text_width(temp_s0, -1) >> 1)), (s16)var_s4, temp_s0);
                        var_s1 = var_s1 + 1;
                        var_s2 = var_s2 + 4;
                        var_s4 = var_s4 + text_line_height();
                    }
                while (var_s1 != 8);
                text_depth_set(-1.0f);
            }
        return 1;
    }
}

PPRet pp_thunk_pause_menu_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_pause_menu_draw(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pause_menu_draw = { "pause_menu_draw", 0x8010B7FCu, "i", 'i', 32, pp_thunk_pause_menu_draw, 'g' };
