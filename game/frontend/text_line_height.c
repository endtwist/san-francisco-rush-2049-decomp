/*
 * text_line_height — returns the line height of the current font.
 *
 * The header bytes b2 and b3 of the font metrics (text.bank) plus the line gap text.line_gap.
 *
 * ROM: 0x800B3F50 (84 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

/* The line height of the current font: header bytes b2 and b3 of the font metrics plus the line gap. */
s16 pp_text_line_height(void)
{
    NlFontMetrics *bank;
    u8 first;

    nat_text_font_tables_refresh();
    bank = text.bank;
    first = bank->hdr.b3;
    nat_text_font_tables_refresh();
    bank = text.bank;       /* the original reads the font pointer again after the second refresh */
    return (s16)(text.line_gap + bank->hdr.b2 + first);
}
