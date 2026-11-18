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

s32 pp_text_font_set(s32 selection);

s32 pp_text_font_set(s32 selection)
{
    s8 old = text.font;
    text.font = (s8)selection;
    if (selection != -1) {
        text.font_slot = res_slot_find(text.font + 38, -1);
        if (text.font_slot < 0) {
            text.font_slot = res_request(text.font + 38, 0, 0, 1, 0);
            res_slot_activate(text.font_slot);
        }
        text.tex_slot = res_slot_find(text.font + 22, -1);
        if (text.tex_slot < 0) {
            text.tex_slot = res_request(text.font + 22, 0, 0, 0, unk_80114740);
            res_slot_activate(text.tex_slot);
        }
        text_font_tables_refresh(old != selection);
    }
    if (selection == 0)
        text_spacing_set(1);
    return old;
}

PPRet pp_thunk_text_font_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_text_font_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_font_set = { "text_font_set", 0x800B4200u, "i", 'i', 32, pp_thunk_text_font_set, 'g' };
