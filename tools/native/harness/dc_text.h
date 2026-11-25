/*
 * dc_text.h -- the text state for the harness (dc-pre: dc_text_prepare();): everything a function that draws or measures text (and the callees it runs for
 * real: text_width, text_draw, text_glyphs_emit, text_font_set) reaches in the state import's tokens.
 *
 *   dc_font_prepare            the font header's table_count byte, which the original never reads (dc_font.h)
 *   nat_font_attach            text.bank / text.glyphs become the metrics objects made from the font block's words
 *   dc_texture_banks_prepare   the texture banks' directory arrays (dc_tex_banks.h)
 *   dc_text_pages_view         the glyph page textures of the font's bank
 */
#ifndef DC_TEXT_H
#define DC_TEXT_H
#include "dc_font.h"
#include "dc_tex_banks.h"

static inline void dc_text_prepare(void)
{
    dc_font_prepare();
    nat_font_attach();
    dc_texture_banks_prepare();
    dc_text_pages_view();
}
#endif
