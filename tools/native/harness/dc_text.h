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
#include <stdlib.h>

int gc_res_open(const char *dir);      /* game/core/core.c */
int gc_res_is_open(void);

/* the resources folder the font loader reads ($RUSH_RESOURCES), opened once: a screen callback's first frame loads its font (text_font_set) */
static inline void dc_text_resources_open(void)
{
    if (!gc_res_is_open())
        gc_res_open(getenv("RUSH_RESOURCES") != NULL ? getenv("RUSH_RESOURCES") : ".");
}

static inline void dc_text_prepare(void)
{
    dc_font_prepare();
    nat_font_attach();
    dc_texture_banks_prepare();
    dc_text_pages_view();
}

/* a screen callback that changes the font (font_size_set, text_font_set) and draws with it: those two are answered (the answered loader brings the font in as the
 * recorded words of its block), so the font tables, the bank and the glyph page textures are made again from those words after each of them (dc_answer_hook,
 * dc_main.c), as dc_text_prepare made them for the font of the entry */
extern void (*dc_answer_hook)(u32 addr);
static void dc_text_font_answered_(u32 addr)
{
    if (addr == 0x800B4200u || addr == 0x800B42F0u)     /* text_font_set, font_size_set */
        dc_text_prepare();
}
static inline void dc_text_prepare_after_font_answers(void)
{
    dc_text_prepare();
    dc_answer_hook = dc_text_font_answered_;
}
#endif
