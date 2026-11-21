/*
 * text_char_spacing_set — sets the text character spacing (0x80149B70).
 *
 * With a >= 0 it stores a in the byte; with a < 0 it reloads the current font from its
 * resource slot (the file's private copy of that reload) and stores the font header's byte +8
 * instead. text_width adds this byte to every glyph width. The file also holds private
 * copies of the reload (ROM 0x800B3D18), the slot-data lookup (0x80096298) and an empty
 * debug hook (0x80096288).
 *
 * ROM: 0x800ED764 (80 bytes)  text_char_spacing_set
 * Native: the font metrics are the loader's NlFontMetrics reached through text.bank, a pointer of the model (native/nat_font.h); the private copies of the refresh, the slot-data lookup and the debug hook are nat_text_font_tables_refresh without its force branch (every caller passes 0) and the empty hook is dropped.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

void pp_text_char_spacing_set(s16 a);

/* With a >= 0 stores a as the character gap; with a < 0 takes the gap from the current font's header (byte 8) after the font is refreshed. */
void pp_text_char_spacing_set(s16 a)
{
    if (a < 0) {
        nat_text_font_tables_refresh();
        text.char_gap = text.bank->hdr.char_gap;
    } else {
        text.char_gap = (u8)a;
    }
}

PPRet pp_thunk_text_char_spacing_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatFontAttach at;

    if ((s16)a[0].v.i < 0) {
        nat_font_attach(&at);
        pp_text_char_spacing_set((s16)a[0].v.i);
        nat_font_detach(&at);
    } else {
        pp_text_char_spacing_set((s16)a[0].v.i);
    }
    return r;
}
const PPPortInfo pp_info_text_char_spacing_set = { "text_char_spacing_set", 0x800ED764u, "i", 'v', 32, pp_thunk_text_char_spacing_set, 'g' };
