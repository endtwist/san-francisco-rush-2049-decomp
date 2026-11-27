/*
 * nat_font.h -- the current text font of the converted text_* functions, on the native state.
 *
 * The font metrics of a font resource (ids 38..53) are native objects (NlFontMetrics of game/native/loaders: header, glyph records, kerning rows) that
 * nat_font.c makes from the bytes of the font block when the block is first asked for (nat_font_bank) and drops when the block is freed or loaded
 * again (nat_font_forget). text.bank / text.glyphs of the model point at them.
 *
 * Each text function of the original holds a private copy of text_font_tables_refresh (ROM 0x800B3D18) and calls it with `force` 0, so the force branch
 * (page texture addresses, line and character gap) never runs there. The refresh follows the font slot (res_slots[text.font_slot].data is the handle
 * of the slot's block, its payload the font block) and, when that is not the font text.bank names, installs it (nat_font_install): text.bank /
 * text.glyphs, the kerning row words in the glyph records (objects and the words of the block), and the character-to-glyph table.
 */
#ifndef NAT_FONT_H
#define NAT_FONT_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_formats.h"

NlFontMetrics *nat_font_bank(const void *block);        /* the metrics of the font in a font block (made from its bytes on first use); NULL for NULL */
u32 nat_font_bank_origin(const NlFontMetrics *m);       /* the original's address of the block a metrics object was made from (heap_payload_origin), 0 when it is none */
void nat_font_forget(const void *block, u32 size);      /* the font block's `size` bytes are freed or loaded again: their metrics go */
void nat_font_reset(void);                              /* every metrics object goes (a new test state) */
void nat_font_header_store(const NlFontMetrics *m);     /* the metrics' header bytes back into the font block (a header byte the game changed) */

/* the row of kerning bytes of a glyph: the glyph record's `image` word is the row's address value as the original stores it (nat_font_install), so the
 * word less the first row's value is the row's offset in the kerning bytes */
static inline const u8 *nat_font_kern_row(const NlFontMetrics *bank, const NlFontGlyph *g)
{
    u32 offset = g->image - bank->kern_origin;

    if (bank->kern == NULL || g->image < bank->kern_origin || offset >= bank->nkern) {
        pp_fault("nat_font_kern_row: kerning row outside the rows", g->image);
    }
    return bank->kern + offset;
}

/* the font text.bank names (NULL when none is installed): a pointer that is no metrics object (the image's word of a test state) is made one */
NlFontMetrics *nat_font_current(void);

/* entry of a thunk whose function reads text.bank / text.glyphs: in a test state (no live memory view) those words are the image's addresses, so the
 * objects are made from the state's bytes; in the running game they are the objects already */
static inline void nat_font_attach(void)
{
    if (nat_state_from_image() && (text.bank == NULL || nat_font_bank_origin(text.bank) == 0)) {
        nat_font_reset();       /* the objects of an earlier test state are not this state's */
    }
    if (text.bank != NULL) {
        text.bank = nat_font_current();
    }
    if (text.glyphs != NULL) {
        text.glyphs = text.bank != NULL ? text.bank->glyph : NULL;
    }
}

/* the font block of the current font slot: the payload of the slot's handle (NULL: none loaded) */
static inline const void *nat_font_slot_block(void)
{
    const HandleSlot *handle = (const HandleSlot *)NAT_AT(res_slots, text.font_slot).data;

    return handle != NULL ? handle->payload : NULL;
}

/* the install block of text_font_tables_refresh for the font in `block` (`force` as the original's argument): returns the metrics now installed */
NlFontMetrics *nat_font_install(const void *block, s32 force);

/* text_font_tables_refresh without its force branch (every caller of the text functions passes 0) */
static inline void nat_text_font_tables_refresh(void)
{
    NlFontMetrics *bank = nat_font_install(nat_font_slot_block(), 0);

    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}

#endif
