/*
 * audio_options_title_box_set — places the title box of the race-setup page.
 *
 * Same layout code as options_title_box_place, for the box at 0x80110648: selects font 13, measures the title (with the player number when 0x8011064C is clear, otherwise a string from the text table),
 * moves the box with ui_box_move or creates it with ui_box_create, centred at x 152.
 *
 * ROM: 0x800D67C0 (332 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_gfx_lock(void);
static void pp_gfx_unlock(void);
static s32 pp_font_set(s32 font);
void pp_audio_options_title_box_set(void);

static
void pp_gfx_lock(void)
{
    {
        rom_osRecvMesg(0x801461D0u, 0, 1);
    }
}

static
void pp_gfx_unlock(void)
{
    {
        rom_osSendMesg(0x801461D0u, 0, 0);
    }
}

static
s32 pp_font_set(s32 font)
{
    {
        s32 old;
        pp_gfx_lock();
        old = text_font_set(font);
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
        if (LD(audio_options.controller_flag))
            {
                pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(_fp + 0), pp_ai(0x8011F6B0u), pp_ai((u32)(pp_ld_s32(0x8015698Cu) + 1)), pp_ai(pp_ld_u32(LD(g_lang_strs) + 233 * 4u)));
                w = text_width(_fp + 0, -1);
            }
        else
            {
                w = text_width(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 52 * 4u), -1);
            }
        if (LD(audio_options.title_box))
            {
                ui_box_move(pp_ld_s32(0x80110648u), 152 - pp_div_s32(w, 2), 6, pp_div_s32(w, 2) + 168, (s16)text_line_height() + 14);
            }
        else
            {
                pp_st_s32(0x80110648u, ui_box_create(152 - pp_div_s32(w, 2), 6, pp_div_s32(w, 2) + 168, (s16)text_line_height() + 14, 176, 0, 0, 0));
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
