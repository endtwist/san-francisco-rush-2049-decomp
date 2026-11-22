/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the lock queue 0x801461D0, calls text_font_set with sel, releases the lock and returns the previous font.
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_res_slot_activate(s32 index);
s32 pp_res_slot_find(s32 arg0, s8 arg1);
void pp_text_font_tables_refresh(s32 force);
s8 pp_text_spacing_set(s8 value);

static s32 text_font_select(s32 selection);
s32 pp_font_size_set(s32 sel);

/* the body of text_font_set (0x800B4200), which the original has inline: it keeps its own calls, which the recorded cases pin */
static s32 text_font_select(s32 selection)
{
    s8 old = text.font;

    text.font = (s8)selection;
    if (selection != -1) {
        text.font_slot = pp_res_slot_find(text.font + 38, -1);
        if (text.font_slot < 0) {
            text.font_slot = res_request(text.font + 38, 0, 0, 1, 0);
            pp_res_slot_activate(text.font_slot);
        }
        text.tex_slot = pp_res_slot_find(text.font + 22, -1);
        if (text.tex_slot < 0) {
            text.tex_slot = res_request(text.font + 22, 0, 0, 0, unk_80114740);
            pp_res_slot_activate(text.tex_slot);
        }
        pp_text_font_tables_refresh(old != selection);
    }
    if (selection == 0)
        pp_text_spacing_set(1);
    return old;
}

s32 pp_font_size_set(s32 sel)
{
    s32 old;

    rom_osRecvMesg(0x801461D0u, 0, 1);
    old = text_font_select(sel);
    rom_osSendMesg(0x801461D0u, 0, 0);
    return old;
}

PPRet pp_thunk_font_size_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_font_size_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_font_size_set = { "font_size_set", 0x800B42F0u, "i", 'i', 32, pp_thunk_font_size_set, 'g' };
