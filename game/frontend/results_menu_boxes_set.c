/*
 * results_menu_boxes_set — creates the boxes of the results menu rows.
 *
 * Loads the font resources if needed (res_slot_find, res_request, res_slot_activate), measures each of the seven row labels with text_width and creates a box per enabled row (results_menu_row_enabled) with
 * ui_box_create; the rows' heights come from text_line_height and the letter spacing is set around the measuring.
 *
 * ROM: 0x800F857C (464 bytes)
 */
#include "pp_rt.h"

static s32 pp_text_font_set(s32 selection);
void pp_results_menu_boxes_set(s32 mode);

static
s32 pp_text_font_set(s32 selection)
{
    {
        s8 old;
        old = pp_ld_s8(0x80149DA0u);
        pp_st_s8(0x80149DA0u, (s8)selection);
        if (selection != -1)
            {
                if (pp_st_s32(0x80149780u, (s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 38)), pp_ai((u32)-1))) < 0)
                    {
                        pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_st_s32(0x80149780u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 38)), pp_ai(0), pp_ai(0), pp_ai(1), pp_ai(0)))));
                    }
                if (pp_st_s32(0x801497A4u, (s32)pp_call_i(0x80097694u, "ii", "res_slot_find", 2, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 22)), pp_ai((u32)-1))) < 0)
                    {
                        pp_call_v(0x8009638Cu, "i", "res_slot_activate", 1, pp_ai((u32)pp_st_s32(0x801497A4u, (s32)pp_call_i(0x80097798u, "iiiii", "res_request", 5, pp_ai((u32)(pp_ld_s8(0x80149DA0u) + 22)), pp_ai(0), pp_ai(0), pp_ai(0), pp_ai((u32)pp_ld_s32(0x80114740u))))));
                    }
                pp_call_v(0x800B3D18u, "i", "text_font_tables_refresh", 1, pp_ai((u32)(old != selection)));
            }
        if (selection == 0)
            {
                (s8)pp_call_i(0x800B41C0u, "i", "text_spacing_set", 1, pp_ai(1));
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
        if (mode == pp_ld_s32(0x80138870u))
            {
                return;
            }
        if (pp_ld_s32(0x80138870u) == 1)
            {
                pp_call_v(0x800B45BCu, "i", "ui_boxes_release_all", 1, pp_ai(0));
            }
        pp_st_s32(0x80138870u, mode);
        if (pp_ld_s32(0x80138870u) == 1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                old = pp_text_font_set(13);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                width = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 4 /*.unk4*/) + 252 /*.unkFC*/)), pp_ai((u32)-1));
                x = pp_ld_u8(0x80114724u + 0 * 1u);
                y = pp_ld_u8(0x80114724u + 1 * 1u);
                h = (s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
                pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(x - pp_div_s32(width, 2) - 8)), pp_ai((u32)(y - 4)), pp_ai((u32)(pp_div_s32(width, 2) + x + 8)), pp_ai((u32)(h + y + 4)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0));
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                old = pp_text_font_set(10);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                width = 0;
                count = 0;
                for (i = 0; i < 7; i++)
                    {
                        if ((s32)pp_call_i(0x800F84B0u, "i", "results_menu_row_enabled", 1, pp_ai((u32)i)) == 1)
                            {
                                y = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E0u + 16 /*.unk10*/) + (u32)(pp_ld_u16(pp_ld_u32(0x8017A4E0u + 12 /*.unkC*/) + 90 /*.unk5A*/) + i) * 4u)), pp_ai((u32)-1));
                                count++;
                                if (width < y)
                                    {
                                        width = y;
                                    }
                            }
                    }
                h = (s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
                pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(x - pp_div_s32(width, 2) - 8)), pp_ai(114), pp_ai((u32)(pp_div_s32(width, 2) + x + 8)), pp_ai((u32)(h * count + 122)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0));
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
