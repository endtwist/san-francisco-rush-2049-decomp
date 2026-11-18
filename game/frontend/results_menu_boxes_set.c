/*
 * results_menu_boxes_set — creates the boxes of the results menu rows.
 *
 * Loads the font resources if needed (res_slot_find, res_request, res_slot_activate), measures each of the seven row labels with text_width and creates a box per enabled row (results_menu_row_enabled) with
 * ui_box_create; the rows' heights come from text_line_height and the letter spacing is set around the measuring.
 *
 * ROM: 0x800F857C (464 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static s32 pp_text_font_set(s32 selection);
void pp_results_menu_boxes_set(s32 mode);

static
s32 pp_text_font_set(s32 selection)
{
    {
        s8 old;
        old = LD(g_text.font);
        ST(g_text.font, (s8)selection);
        if (selection != -1)
            {
                if (pp_st_s32(0x80149780u, res_slot_find(pp_ld_s8(0x80149DA0u) + 38, -1)) < 0)
                    {
                        res_slot_activate(pp_st_s32(0x80149780u, res_request(pp_ld_s8(0x80149DA0u) + 38, 0, 0, 1, 0)));
                    }
                if (pp_st_s32(0x801497A4u, res_slot_find(pp_ld_s8(0x80149DA0u) + 22, -1)) < 0)
                    {
                        res_slot_activate(pp_st_s32(0x801497A4u, res_request(pp_ld_s8(0x80149DA0u) + 22, 0, 0, 0, pp_ld_s32(0x80114740u))));
                    }
                text_font_tables_refresh(old != selection);
            }
        if (selection == 0)
            {
                text_spacing_set(1);
            }
        return old;
    }
}

void pp_results_menu_boxes_set(s32 mode)
{
    {
        s32 width;
        s32 x;
        s32 y;
        s32 h;
        s32 count;
        s32 i;
        s32 old;
        if (mode == LD(results_menu.mode))
            {
                return;
            }
        if (LD(results_menu.mode) == 1)
            {
                ui_boxes_release_all(0);
            }
        ST(results_menu.mode, mode);
        if (LD(results_menu.mode) == 1)
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                old = pp_text_font_set(13);
                rom_osSendMesg(0x801461D0u, 0, 0);
                width = text_width(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*.unk4*/) + 252 /*.unkFC*/), -1);
                x = pp_ld_u8(0x80114724u + 0 * 1u);
                y = pp_ld_u8(0x80114724u + 1 * 1u);
                h = (s16)text_line_height();
                ui_box_create(x - pp_div_s32(width, 2) - 8, y - 4, pp_div_s32(width, 2) + x + 8, h + y + 4, 176, 0, 0, 0);
                rom_osRecvMesg(0x801461D0u, 0, 1);
                old = pp_text_font_set(10);
                rom_osSendMesg(0x801461D0u, 0, 0);
                width = 0;
                count = 0;
                for (i = 0; i < 7; i++)
                    {
                        if (results_menu_row_enabled(i) == 1)
                            {
                                y = text_width(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 90 /*.unk5A*/) + i) * 4u), -1);
                                count++;
                                if (width < y)
                                    {
                                        width = y;
                                    }
                            }
                    }
                h = (s16)text_line_height();
                ui_box_create(x - pp_div_s32(width, 2) - 8, 114, pp_div_s32(width, 2) + x + 8, h * count + 122, 176, 0, 0, 0);
            }
    }
}

PPRet pp_thunk_results_menu_boxes_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_boxes_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_results_menu_boxes_set = { "results_menu_boxes_set", 0x800F857Cu, "i", 'v', 32, pp_thunk_results_menu_boxes_set, 'g' };
