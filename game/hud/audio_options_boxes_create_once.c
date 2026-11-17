/*
 * audio_options_boxes_create_once — builds a text box once.
 *
 * Returns 1. On the first call (flag 0x80110634) outside the front-end states it sets font 13, records whether the current pad is disconnected
 * (0x8011064C), runs audio_options_title_box_set, and creates a box with ui_box_create sized from the text line height and the rectangle at 0x80110650.
 *
 * ROM: 0x800FECA4 (352 bytes)
 */
#include "pp_rt.h"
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
    {
        s16 h;
        if (!pp_ld_s8(0x80110634u))
            {
                if (!(pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_font_set(13);
                        pp_st_s8(0x8011064Cu, (s8)!pp_ld_s8(0x80156CF0u + (u32)pp_ld_s32(0x8015698Cu) * 16u + 0 /*.flag*/));
                        pp_call_v(0x800D67C0u, "", "audio_options_title_box_set", 0);
                        h = (s16)((s16)text_line_height() * 2 + 10);
                        pp_font_set(10);
                        ui_box_create(pp_ld_s32(0x80110650u + 0 * 4u) - 8, h - 4, pp_ld_s32(0x80110650u + 1 * 4u) + pp_ld_s32(0x80110650u + 0 * 4u) + 8, h + pp_ld_s32(0x80110650u + 2 * 4u) + 4, 176, 0, 0, 0);
                    }
                pp_st_s8(0x80110634u, 1);
            }
        return 1;
    }
}

PPRet pp_thunk_audio_options_boxes_create_once(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_audio_options_boxes_create_once((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_options_boxes_create_once = { "audio_options_boxes_create_once", 0x800FECA4u, "i", 'i', 32, pp_thunk_audio_options_boxes_create_once, 'g' };
