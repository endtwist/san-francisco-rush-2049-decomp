/*
 * text_spacing_set — sets the letter spacing byte of the current font.
 *
 * Waits for the font setup, stores value in byte +9 of the font record (pointer 0x801497F0) and returns the old value.
 *
 * ROM: 0x800B41C0 (64 bytes)
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank, a pointer of the model (native/nat_font.h); the refresh helper of the original is nat_text_font_tables_refresh without its force branch (every caller passes 0).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

s8 pp_text_spacing_set(s8 value);

/* Sets the spacing byte (header byte 9) of the current font's metrics and returns the old one. */
s8 pp_text_spacing_set(s8 value)
{
    NlFontMetrics *bank;
    s8 old;

    nat_text_font_tables_refresh();
    bank = text.bank;
    old = (s8)bank->hdr.monospace;
    bank->hdr.monospace = (u8)value;
    return old;
}

PPRet pp_thunk_text_spacing_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatFontAttach at;

    nat_font_attach(&at);
    r.i = (u32)(s32)pp_text_spacing_set((s8)a[0].v.i);
    nat_font_detach(&at);
    return r;
}
const PPPortInfo pp_info_text_spacing_set = { "text_spacing_set", 0x800B41C0u, "i", 'i', 8, pp_thunk_text_spacing_set, 'g' };
