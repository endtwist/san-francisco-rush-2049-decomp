/*
 * text_char_spacing_set — sets the text character spacing.
 *
 * With a >= 0 it stores a in the byte; with a < 0 it reloads the current font from its
 * resource slot (the file's private copy of that reload) and stores the font header's byte +8
 * instead. text_width adds this byte to every glyph width. The file also holds private
 * copies of the reload (ROM text_font_tables_refresh), the slot-data lookup and an empty
 * debug hook.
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
