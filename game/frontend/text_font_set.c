/*
 * text_font_set — selects the current font and makes sure its resources are loaded.
 *
 * Stores the font number in 0x80149DA0 and returns the previous one. For a number other than -1 it finds the font's two resources (slots 38 + font and
 * 22 + font), requesting and activating them when absent.
 *
 * ROM: 0x800B4200 (232 bytes)
 * Native: the font number, the two resource slots and the load flags word are text.font, text.font_slot, text.tex_slot and unk_80114740 of native/types.h.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_res_slot_activate(s32 index);   /* memory/res_slot_activate.c */
s32 pp_res_slot_find(s32 arg0, s8 arg1);   /* memory/res_slot_find.c */

s32 pp_text_font_set(s32 selection)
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

/* the font changes under the text display lock (the HUD callbacks that draw text switch fonts this way) */
s32 pp_text_font_set_locked(s32 selection)
{
    s32 old;

    pp_text_lock_acquire();
    old = pp_text_font_set(selection);
    pp_text_lock_release();
    return old;
}

PPRet pp_thunk_text_font_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_text_font_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_font_set = { "text_font_set", 0x800B4200u, "i", 'i', 32, pp_thunk_text_font_set, 'g' };
