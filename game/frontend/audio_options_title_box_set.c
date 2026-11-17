/*
 * audio_options_title_box_set — places the title box of the race-setup page.
 *
 * Same layout code as options_title_box_place, for the box at 0x80110648: selects font 13, measures the title (with the player number when 0x8011064C is clear, otherwise a string from the text table),
 * moves the box with ui_box_move or creates it with ui_box_create, centred at x 152.
 *
 * ROM: 0x800D67C0 (332 bytes)
 */
#include "pp_rt.h"

static void pp_gfx_lock(void);
static void pp_gfx_unlock(void);
static s32 pp_font_set(s32 font);
void pp_audio_options_title_box_set(void);

static
void pp_gfx_lock(void)
{
    {
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    }
}

static
void pp_gfx_unlock(void)
{
    {
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    }
}

static
s32 pp_font_set(s32 font)
{
    {
        s32 old;
        pp_gfx_lock();
        old = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)font));
        pp_gfx_unlock();
        return old;
    }
}

void pp_audio_options_title_box_set(void)
{
    PP_FRAME(_fp, 80);
    {
        s32 w;
        pp_font_set(13);
        if (pp_ld_s8(0x8011064Cu))
            {
                pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(_fp + 0), pp_ai(0x8011F6B0u), pp_ai((u32)(pp_ld_s32(0x8015698Cu) + 1)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 233 * 4u)));
                w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(_fp + 0), pp_ai((u32)-1));
            }
        else
            {
                w = (s32)pp_call_i(0x800B3FA4u, "ii", "text_width", 2, pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 52 * 4u)), pp_ai((u32)-1));
            }
        if (pp_ld_s32(0x80110648u))
            {
                pp_call_v(0x800B39BCu, "iiiii", "ui_box_move", 5, pp_ai((u32)pp_ld_s32(0x80110648u)), pp_ai((u32)(152 - pp_div_s32(w, 2))), pp_ai(6), pp_ai((u32)(pp_div_s32(w, 2) + 168)), pp_ai((u32)((s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0) + 14)));
            }
        else
            {
                pp_st_s32(0x80110648u, (s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(152 - pp_div_s32(w, 2))), pp_ai(6), pp_ai((u32)(pp_div_s32(w, 2) + 168)), pp_ai((u32)((s16)pp_call_i(0x800B3F50u, "", "text_line_height", 0) + 14)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0)));
            }
    }
}

PPRet pp_thunk_audio_options_title_box_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_title_box_set();
    return r;
}
const PPPortInfo pp_info_audio_options_title_box_set = { "audio_options_title_box_set", 0x800D67C0u, "", 'v', 32, pp_thunk_audio_options_title_box_set, 'g' };
