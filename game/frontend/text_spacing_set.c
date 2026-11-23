/*
 * text_spacing_set — sets the monospace byte of the current font.
 *
 * Waits for the font setup, stores value in the monospace member of the font header (the byte text_width reads as hdr.monospace) and returns the old
 * value.
 *
 * ROM: 0x800B41C0 (64 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_font.h"

/* Sets the monospace byte of the current font's metrics header and returns the old one. */
s8 pp_text_spacing_set(s8 value)
{
    NlFontMetrics *bank;
    s8 old;

    nat_text_font_tables_refresh();
    bank = text.bank;
    old = (s8)bank->hdr.monospace;
    bank->hdr.monospace = (u8)value;
    nat_font_header_store(bank);
    return old;
}
