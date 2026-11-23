/*
 * nat_font.h -- the current text font of the converted text_* functions, on the native state.
 *
 * The font metrics of a font resource (ids 38..53) are native objects (NlFontMetrics of game/native/loaders: header, glyph records, kerning rows) that
 * nat_font.c makes from the bytes of the font block when an address is first asked for (nat_font_bank) and drops when the block is freed or loaded
 * again (nat_font_forget). text.bank / text.glyphs of the model point at them; text.bank maps to the font's address and back (pointer-only map entries).
 *
 * Each text function of the original holds a private copy of text_font_tables_refresh (ROM 0x800B3D18) and calls it with `force` 0, so the force branch
 * (page texture addresses, line and character gap) never runs there. The refresh follows the font slot (arr_80156D38[text.font_slot].p0C is the handle
 * of the slot's block, the word it holds is the font's address) and, when that is not the font text.bank names, installs it (nat_font_install): text.bank /
 * text.glyphs, the kerning row addresses in the glyph records (objects and the words of the block), and the character-to-glyph table.
 */
#ifndef NAT_FONT_H
#define NAT_FONT_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_formats.h"

NlFontMetrics *nat_font_bank(u32 n64);                  /* the metrics of the font at an address (made from its bytes on first use); NULL for 0 */
u32 nat_font_bank_n64(const NlFontMetrics *m);          /* the address a metrics object was made from, 0 when it is none */
void nat_font_forget(u32 addr, u32 size);               /* the font block [addr, addr + size) is freed or loaded again: its metrics go */
void nat_font_reset(void);                              /* every metrics object goes (a new test state) */
void nat_font_header_store(const NlFontMetrics *m);     /* the metrics' header bytes back into the font block (a header byte the game changed) */

/* the row of kerning bytes of a glyph (the glyph record's `image` word is its address: the end state holds it as a pointer) */
static inline const u8 *nat_font_kern_row(const NlFontMetrics *bank, const NlFontGlyph *g)
{
    if (bank->kern == NULL || g->image < bank->nkern) {
        pp_fault("nat_font_kern_row: kerning row outside the window", g->image);
    }
    return bank->kern + (g->image - bank->nkern);
}

/* the font text.bank names (NULL when none is installed): a pointer that is no metrics object (the image's word of a test state) is made one */
static inline NlFontMetrics *nat_font_current(void)
{
    u32 addr;

    if (text.bank == NULL) {
        return NULL;
    }
    addr = nat_font_bank_n64(text.bank);
    return nat_font_bank(addr != 0 ? addr : nat_map_n64(text.bank));
}

/* entry of a thunk whose function reads text.bank / text.glyphs: in a test state (no live memory view) those words are the image's addresses, so the
 * objects are made from the state's bytes; in the running game they are the objects already */
static inline void nat_font_attach(void)
{
    if (!nat_is_attached() && (text.bank == NULL || nat_font_bank_n64(text.bank) == 0)) {
        nat_font_reset();       /* the objects of an earlier test state are not this state's */
    }
    if (text.bank != NULL) {
        text.bank = nat_font_current();
    }
    if (text.glyphs != NULL) {
        text.glyphs = text.bank != NULL ? text.bank->glyph : NULL;
    }
}

/* the address of the font metrics of the current font slot: the word the slot's handle holds */
static inline u32 nat_font_slot_addr(void)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, text.font_slot);

    return nat_peek_u32(slot->p0C);
}

/* the install block of text_font_tables_refresh for the font at `addr` (`force` as the original's argument): returns the metrics now installed */
static inline NlFontMetrics *nat_font_install(u32 addr, s32 force)
{
    NlFontMetrics *bank = nat_font_bank(addr);
    s32 i;

    if (force || bank != text.bank) {
        u32 p;

        text.bank = bank;
        text.glyphs = bank->glyph;
        p = addr + (u32)(bank->hdr.table_count * 12) * 1u + NL_FONTHDR_SIZE;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = p;
                nat_poke_u32(addr + NL_FONTHDR_SIZE + (u32)i * NL_FONTGLYPH_SIZE, p);
                p += (u32)(s32)bank->hdr.table_count * 1u;
            }
        }
        for (i = 0; i < 256; i++) {
            text.char_to_glyph[i] = -1;
        }
        for (i = 0; i < bank->hdr.table_count; i++) {
            text.char_to_glyph[bank->glyph[i].code] = (s16)i;
        }
    }
    return text.bank;
}

/* text_font_tables_refresh without its force branch (every caller of the text functions passes 0) */
static inline void nat_text_font_tables_refresh(void)
{
    NlFontMetrics *bank = nat_font_install(nat_font_slot_addr(), 0);

    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}

#endif
