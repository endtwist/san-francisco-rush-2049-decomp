/*
 * audio_options_boxes_create_once — builds a text box once.
 *
 * Returns 1. On the first call (flag 0x80110634) outside the front-end states it sets font 13, records whether the current pad is disconnected
 * (0x8011064C), runs audio_options_title_box_set, and creates a box with ui_box_create sized from the text line height and the rectangle at 0x80110650.
 *
 * ROM: 0x800FECA4 (352 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

static void pp_gfx_lock(void);
static void pp_gfx_unlock(void);
static s32 pp_font_set(s32 font);
s32 pp_audio_options_boxes_create_once(s32 arg0);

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

s32 pp_audio_options_boxes_create_once(s32 arg0)
{
    s16 h;

    if (!audio_options.boxes_created) {
        if (!(gstate & 2080636926u)) {
            pp_font_set(13);
            audio_options.controller_flag = (s8)!NAT_AT(pads, unk_8015698C).connected;
            audio_options_title_box_set();
            h = (s16)((s16)text_line_height() * 2 + 10);
            pp_font_set(10);
            ui_box_create(audio_options.layout_x - 8, h - 4, audio_options.layout_width + audio_options.layout_x + 8,
                          h + audio_options.layout_height + 4, 176, 0, 0, 0);
        }
        audio_options.boxes_created = 1;
    }
    return 1;
}

PPRet pp_thunk_audio_options_boxes_create_once(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_options_boxes_create_once((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_options_boxes_create_once = { "audio_options_boxes_create_once", 0x800FECA4u, "i", 'i', 32, pp_thunk_audio_options_boxes_create_once, 'g' };
