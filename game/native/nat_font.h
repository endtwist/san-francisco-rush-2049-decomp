/*
 * nat_font.h -- the current text font of the converted text_* functions, on the native state.
 *
 * Each text function of the original holds a private copy of text_font_tables_refresh (ROM 0x800B3D18) and calls it with `force` 0, so the
 * force branch (page texture addresses, line and character gap) never runs and is not carried over. The refresh follows the font slot
 * (arr_80156D38[text.font_slot].p0C: the slot data, whose first word is the address of the font metrics) and, when that is not the
 * font text.bank names, installs it: text.bank / text.glyphs (pointers of the model to the loader's metrics and glyph records), the glyph image addresses of a font with kerning data, and
 * the character-to-glyph table. The font metrics are the loader's NlFontMetrics (header and glyph records, game/native/loaders): a native
 * function reaches them through the address map (nat_map_host of an address word), as the renderer reaches display lists.
 *
 * The diffcheck thunk has only image words, so nat_font_attach decodes the metrics of the current and of the slot's font out of the native
 * state into NlFontMetrics objects, registers them (and the slot data word) at their N64 addresses, and nat_font_detach writes the header and the
 * glyph records back and unregisters them. A converted caller in the end state finds the loader's own objects registered already.
 */
#ifndef NAT_FONT_H
#define NAT_FONT_H
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/loaders/nl_formats.h"

typedef struct NatFontSlotData {
    u32 bank;           /* the address of the font metrics */
} NatFontSlotData;

/* the row of kerning bytes of a glyph (the glyph record's `image` word is its address: the end state holds it as a pointer) */
static inline const u8 *nat_font_kern_row(const NlFontMetrics *bank, const NlFontGlyph *g)
{
    if (bank->kern == NULL || g->image < bank->nkern) {
        pp_fault("nat_font_kern_row: kerning row outside the window", g->image);
    }
    return bank->kern + (g->image - bank->nkern);
}

static inline NlFontMetrics *nat_font_adopt(u32 n64);

/* the metrics loaded at an N64 address; an address the thunk did not register (a font a callee installed during the call, such as the slot font of a
 * text_font_set) is decoded from the state on first use (nat_font_adopt, thunk-side glue) */
static inline NlFontMetrics *nat_font_bank(u32 n64)
{
    void *p;

    if (n64 == 0) {
        return NULL;
    }
    if (nat_foreign_host(n64) == NULL) {
        return nat_font_adopt(n64);
    }
    p = nat_map_host(n64);
    return (NlFontMetrics *)p;
}

/* the font text.bank names once a replayed text_font_tables_refresh (a registry callee: the harness applies its effect word by word, so the pointer
 * word may be a token for a font nobody registered) has installed it: decoded on first use. In the end state this is text.bank itself. */
static inline NlFontMetrics *nat_font_current(void)
{
    return text.bank != NULL ? nat_font_bank(nat_map_n64(text.bank)) : NULL;
}

static inline void nat_text_font_tables_refresh(void)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, text.font_slot);
    NatFontSlotData *data = (NatFontSlotData *)nat_map_host(slot->p0C);
    NlFontMetrics *bank = nat_font_bank(data->bank);
    s32 i;

    if (bank != text.bank) {
        u32 p;

        text.bank = bank;
        text.glyphs = bank->glyph;
        p = data->bank + NL_FONTHDR_SIZE + (u32)bank->hdr.table_count * NL_FONTGLYPH_SIZE;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = p;
                p += (u32)bank->hdr.table_count;
            }
        }
        for (i = 0; i < 256; i++) {
            text.char_to_glyph[i] = -1;
        }
        for (i = 0; i < bank->hdr.table_count; i++) {
            text.char_to_glyph[bank->glyph[i].code] = (s16)i;
        }
    }
    text.tex_fmt = bank->hdr.mode == 1 ? 4 : 3;
    text.tex_siz = bank->hdr.mode == 1 ? 0 : 1;
}

/* ---- harness side (thunks) ---------------------------------------------------------------------------------------------------- */
typedef struct NatFontAttach {
    NatFontSlotData data;
    u32 data_addr;
    int n;
    u32 addr[2];
    NatWin win[2];
    NatWin kwin[2];
    NlFontMetrics m[2];
    u32 bank_n64, glyphs_n64;   /* text.bank / text.glyphs as the addresses the export writes */
} NatFontAttach;

static inline void nat_font_open(NatFontAttach *a, u32 addr)
{
    NlFontMetrics *m;
    u8 *p;
    u32 count = 255, k;     /* the header's table_count is a byte: the decode takes the 255 records a table can hold (the image words a call did not read are zero) */

    if (addr == 0) {
        return;
    }
    for (k = 0; k < (u32)a->n; k++) {
        if (a->addr[k] == addr) {
            return;
        }
    }
    k = (u32)a->n++;
    a->addr[k] = addr;
    m = &a->m[k];
    p = nat_win_open(&a->win[k], addr, NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE);
    memset(m, 0, sizeof *m);
    nl_FontHdr_read(&m->hdr, p);
    m->glyph = (NlFontGlyph *)calloc(count ? count : 1, sizeof(NlFontGlyph));
    for (u32 i = 0; i < count; i++) {
        nl_FontGlyph_read(&m->glyph[i], p + NL_FONTHDR_SIZE + NL_FONTGLYPH_SIZE * i);
    }
    if (m->hdr.kerning != 0) {
        /* the kerning rows: glyph i's row is at the address its `image` word holds (nat_text_font_tables_refresh sets row i to the rows that follow the
         * glyph records, table_count bytes each). One window over all the rows the records name; kern[0] is the lowest row and nkern its N64 address. */
        u32 lo = 0, hi = 0, i, nrec = m->hdr.table_count ? m->hdr.table_count : count;

        for (i = 0; i < nrec; i++) {
            u32 im = m->glyph[i].image;
            if (im < 0x80000000u || im >= 0x80800000u) continue;     /* a word a call did not read is zero; a kerning row is an address in RDRAM */
            if (lo == 0 || im < lo) lo = im;
            if (im > hi) hi = im;
        }
        if (lo != 0) {
            m->kern = nat_win_open(&a->kwin[k], lo, hi - lo + 256);
            m->nkern = lo;
        }
    }
    nat_foreign_add(addr, NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE, m, sizeof *m, 0, 0, "font metrics");
    nat_foreign_add(addr + NL_FONTHDR_SIZE, count * NL_FONTGLYPH_SIZE, m->glyph, count * sizeof(NlFontGlyph), NL_FONTGLYPH_SIZE,
                    sizeof(NlFontGlyph), "font glyphs");
}

/* fonts decoded on first use during a call (nat_font_bank); nat_font_detach writes them back and drops them */
#define NAT_FONT_LAZY 8
static NatFontAttach nat_font_lazy[NAT_FONT_LAZY];
static int nat_font_lazy_n;

static inline NlFontMetrics *nat_font_adopt(u32 n64)
{
    NatFontAttach *a;

    if (nat_font_lazy_n == NAT_FONT_LAZY) {
        pp_fault("nat_font_adopt: too many fonts", n64);
    }
    a = &nat_font_lazy[nat_font_lazy_n++];
    memset(a, 0, sizeof *a);
    nat_font_open(a, n64);
    return (NlFontMetrics *)nat_map_host(n64);
}

static inline void nat_font_attach(NatFontAttach *a)
{
    ResSlot *slot = &NAT_AT(arr_80156D38, text.font_slot);

    a->n = 0;
    a->data_addr = slot->p0C;
    a->data.bank = a->data_addr ? nat_peek_u32(a->data_addr) : 0;
    if (a->data_addr) {
        nat_foreign_add(a->data_addr, 4, &a->data, sizeof a->data, 0, 0, "font slot data");
    }
    nat_font_open(a, text.bank != NULL ? nat_map_n64(text.bank) : 0);
    nat_font_open(a, a->data.bank);
    /* the pointer words of the model now name the registered objects (the import left tokens for the addresses) */
    a->bank_n64 = text.bank != NULL ? nat_map_n64(text.bank) : 0;
    a->glyphs_n64 = text.glyphs != NULL ? nat_map_n64(text.glyphs) : 0;
    text.bank = (NlFontMetrics *)nat_map_host(a->bank_n64);
    text.glyphs = (NlFontGlyph *)nat_map_host(a->glyphs_n64);
}

static inline void nat_font_detach(NatFontAttach *a)
{
    int k;

    /* the objects go away: the pointer words go back to the addresses (tokens) that the export turns into words */
    a->bank_n64 = text.bank != NULL ? nat_map_n64(text.bank) : 0;
    a->glyphs_n64 = text.glyphs != NULL ? nat_map_n64(text.glyphs) : 0;
    while (nat_font_lazy_n > 0) {
        NatFontAttach *l = &nat_font_lazy[--nat_font_lazy_n];
        int j;

        for (j = 0; j < l->n; j++) {
            NlFontMetrics *m = &l->m[j];
            u32 count = m->hdr.table_count;

            nl_FontHdr_write(&m->hdr, l->win[j].p);
            for (u32 i = 0; i < count; i++) {
                nl_FontGlyph_write(&m->glyph[i], l->win[j].p + NL_FONTHDR_SIZE + NL_FONTGLYPH_SIZE * i);
            }
            nat_foreign_remove(m->glyph);
            nat_foreign_remove(m);
            nat_win_close(&l->win[j]);
            if (m->kern != NULL) {
                nat_win_close(&l->kwin[j]);
            }
            free(m->glyph);
        }
    }

    for (k = 0; k < a->n; k++) {
        NlFontMetrics *m = &a->m[k];
        u32 count = m->hdr.table_count;

        nl_FontHdr_write(&m->hdr, a->win[k].p);
        for (u32 i = 0; i < count; i++) {
            nl_FontGlyph_write(&m->glyph[i], a->win[k].p + NL_FONTHDR_SIZE + NL_FONTGLYPH_SIZE * i);
        }
        nat_foreign_remove(m->glyph);
        nat_foreign_remove(m);
        nat_win_close(&a->win[k]);
        if (m->kern != NULL) {
            nat_win_close(&a->kwin[k]);
        }
        free(m->glyph);
    }
    if (a->data_addr) {
        nat_foreign_remove(&a->data);
    }
    text.bank = (NlFontMetrics *)nat_map_host(a->bank_n64);
    text.glyphs = (NlFontGlyph *)nat_map_host(a->glyphs_n64);
}

#endif
