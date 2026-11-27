/*
 * nat_font.c -- the font metrics of the text functions as native objects (nat_font.h).
 *
 * A font resource (ids 38..53) is a 16-byte header, table_count 12-byte glyph records and, with kerning, table_count rows of table_count bytes. The text
 * functions read it through text.bank (NlFontMetrics: the header, the glyph records as structs, the kerning rows as a byte copy). The objects are made
 * from the bytes of the font block (the heap payload the font slot's handle names) the first time the block is asked for, and live until the block is
 * freed or loaded again (nat_font_forget). The bytes of the block stay the game's memory: a header byte the game changes and the kerning row words the
 * refresh writes into the glyph records go into the block's bytes too. An entry is found by its block pointer, and the free hook names the payload
 * range by its place; an entry also keeps its block's origin (heap_payload_origin), the value the kerning row words are made from.
 */
#include <stdlib.h>
#include <string.h>
#include "native/nat_font.h"
#include "native/nat_heap.h"

#define NAT_FONT_MAX 48

typedef struct NatFontEnt {
    u8 *block;                      /* the font block's bytes, NULL when the entry is free */
    u32 origin;                     /* the original's address of the block (heap_payload_origin): the base of the kerning row words */
    u32 size;                       /* bytes the entry decoded (header, records, kerning rows) */
    NlFontMetrics m;
    NlFontGlyph glyph[256];         /* the records of a table (the count is a byte) */
} NatFontEnt;

static NatFontEnt font_ent[NAT_FONT_MAX];
static unsigned font_next;          /* round robin victim when the table is full */

static void put_be32(u8 *p, u32 v)
{
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

static void font_drop(NatFontEnt *e)
{
    if (e->block == NULL) {
        return;
    }
    nat_heap_records_detach(e->glyph);
    nat_heap_records_detach(&e->m);
    if (text.bank == &e->m) {
        text.bank = NULL;
        text.glyphs = NULL;
    }
    free(e->m.kern);
    memset(e, 0, sizeof *e);
}

/* the font's bytes [0, n) of the block as the game holds them: a record over the block's bytes (a view another reader made there) is written into them first */
static void font_bytes(const u8 *block, u8 *dst, u32 n)
{
    if (nat_heap_is_place(block)) {
        nat_heap_read(block, dst, n);
    } else {
        memcpy(dst, block, n);
    }
}

static void font_decode(NatFontEnt *e, u8 *block)
{
    u32 i, count, n;
    u8 hdr[NL_FONTHDR_SIZE];
    u8 *bytes;

    memset(e, 0, sizeof *e);
    e->block = block;
    e->origin = heap_payload_origin(block);
    font_bytes(block, hdr, NL_FONTHDR_SIZE);
    nl_FontHdr_read(&e->m.hdr, hdr);
    count = e->m.hdr.table_count;
    n = NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE + (e->m.hdr.kerning != 0 ? count * count : 0);
    bytes = (u8 *)malloc(n);
    if (bytes == NULL) {
        pp_fault("nat_font_bank: out of host memory", n);
    }
    font_bytes(block, bytes, n);
    for (i = 0; i < count; i++) {
        nl_FontGlyph_read(&e->glyph[i], bytes + NL_FONTHDR_SIZE + NL_FONTGLYPH_SIZE * i);
    }
    e->m.glyph = e->glyph;
    e->size = NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE;
    if (e->m.hdr.kerning != 0 && count != 0) {
        e->m.kern = (u8 *)malloc(count * count);
        memcpy(e->m.kern, bytes + e->size, count * count);
        e->m.nkern = count * count;
        e->m.kern_origin = e->origin + e->size;
        e->size += count * count;
    }
    free(bytes);
    /* the metrics are the records over the header and glyph record bytes of the block (text.bank / text.glyphs name them in the original) */
    nat_heap_records_attach(NAT_SID_NlFontMetrics, block, &e->m, 1, NL_FONTHDR_SIZE);
    if (count != 0)
        nat_heap_records_attach(NAT_SID_NlFontGlyph, block + NL_FONTHDR_SIZE, e->glyph, count, NL_FONTGLYPH_SIZE);
}

static NatFontEnt *font_entry(const NlFontMetrics *m)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        if (font_ent[i].block != NULL && &font_ent[i].m == m) {
            return &font_ent[i];
        }
    }
    return NULL;
}

static void font_payload_forget(void *payload, u32 size);

NlFontMetrics *nat_font_bank(const void *block)
{
    unsigned i;
    NatFontEnt *e = NULL;

    if (block == NULL) {
        return NULL;
    }
    if (nat_heap_is_place(block)) {
        block = nat_heap_arena_place(block);   /* the block is its arena bytes, whatever record over them the pointer names */
    }
    for (i = 0; i < NAT_FONT_MAX; i++) {
        if (font_ent[i].block == block) {
            return &font_ent[i].m;
        }
    }
    for (i = 0; i < NAT_FONT_MAX && e == NULL; i++) {
        if (font_ent[i].block == NULL) {
            e = &font_ent[i];
        }
    }
    for (i = 0; i < NAT_FONT_MAX && e == NULL; i++) {
        NatFontEnt *v = &font_ent[(font_next + i) % NAT_FONT_MAX];

        if (&v->m != text.bank) {
            font_next = (unsigned)((v - font_ent) + 1);
            font_drop(v);
            e = v;
        }
    }
    if (e == NULL) {
        pp_fault("nat_font_bank: no free font entry", 0);
    }
    font_decode(e, (u8 *)block);
    nat_heap_free_hook_add(font_payload_forget);
    return &e->m;
}

u32 nat_font_bank_origin(const NlFontMetrics *m)
{
    const NatFontEnt *e = font_entry(m);

    return e != NULL ? e->origin : 0;
}

void nat_font_forget(const void *block, u32 size)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        NatFontEnt *e = &font_ent[i];

        if (e->block != NULL && e->block < (const u8 *)block + size && (const u8 *)block < e->block + e->size) {
            font_drop(e);
        }
    }
}

/* the free hook: the payload [payload, payload + size) leaves its block */
static void font_payload_forget(void *payload, u32 size)
{
    nat_font_forget(payload, size);
}

void nat_font_reset(void)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        font_drop(&font_ent[i]);
    }
}

/* the header of a font's metrics goes back into the bytes of its block (the block stays the game's memory: a header byte the game changes, the spacing byte,
 * is a byte of the block the state compare reads) */
void nat_font_header_store(const NlFontMetrics *m)
{
    NatFontEnt *e = font_entry(m);

    if (e != NULL) {
        nl_FontHdr_write(&m->hdr, e->block);
    }
}

/* A pointer that is no metrics object (a state read back from the image: the word is the font block's address) names the font block's place: the arena
 * byte, or a record over the block's first bytes. The metrics are the block's, made from the arena bytes, and text.bank names them from here on (the
 * original's word is the same address); text.glyphs too when it names the block's glyph records. */
NlFontMetrics *nat_font_current(void)
{
    const void *block;
    NlFontMetrics *bank;

    if (text.bank == NULL) {
        return NULL;
    }
    if (font_entry(text.bank) != NULL) {
        return text.bank;
    }
    block = nat_heap_is_place(text.bank) ? nat_heap_arena_place(text.bank) : (const void *)text.bank;
    bank = nat_font_bank(block);
    if (text.glyphs != NULL && !nat_is_token(text.glyphs) && nat_heap_is_place(text.glyphs) && nat_heap_is_place(block) &&
        heap_payload_origin(text.glyphs) == heap_payload_origin(block) + NL_FONTHDR_SIZE) {
        text.glyphs = bank->glyph;
    }
    text.bank = bank;
    return bank;
}

/* the kerning rows follow the glyph records in the block; each glyph record's `image` word names its row there: the value the original stores (the row's
 * address, the block's origin + the row's offset), written into the record object and into the block's bytes */
NlFontMetrics *nat_font_install(const void *block, s32 force)
{
    NlFontMetrics *bank = nat_font_bank(block);
    s32 i;

    /* the original compares the block's address with the cached one (text.bank): a cached pointer that names the block's bytes rather than its entry (a
     * state read back from the image, before the block was asked for) is the same font */
    if (force || bank != nat_font_current()) {
        NatFontEnt *e = font_entry(bank);
        u32 row = bank->kern_origin;

        text.bank = bank;
        text.glyphs = bank->glyph;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = row;
                put_be32(e->block + NL_FONTHDR_SIZE + (u32)i * NL_FONTGLYPH_SIZE, row);
                row += (u32)(s32)bank->hdr.table_count;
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
