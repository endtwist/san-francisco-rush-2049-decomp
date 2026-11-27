/*
 * nat_font.c -- the font metrics of the text functions as native objects (nat_font.h).
 *
 * A font resource (ids 38..53) is a 16-byte header, table_count 12-byte glyph records and, with kerning, table_count rows of table_count bytes. The text
 * functions read it through text.bank (NlFontMetrics: the header, the glyph records as structs, the kerning rows as a byte copy). The objects are made
 * from the bytes of the font block the first time an address is asked for and live until the block is freed or loaded again (nat_font_forget); the bytes
 * of the block stay the game's memory (the refresh writes the kerning row addresses into the glyph records there too), so address-based code reads the same
 * words as before. They are registered in the address map as pointer-only entries ("map": text.bank maps to the font's address and back; no byte of the
 * font block is taken from the memory view).
 */
#include <stdlib.h>
#include <string.h>
#include "native/nat_font.h"
#include "native/nat_heap.h"

#define NAT_FONT_MAX 48

typedef struct NatFontEnt {
    u32 addr;                       /* the font block's N64 address, 0 when the entry is free */
    u32 size;                       /* bytes the entry decoded (header, records, kerning rows) */
    NlFontMetrics m;
    NlFontGlyph glyph[256];         /* the records of a table (the count is a byte) */
} NatFontEnt;

static NatFontEnt font_ent[NAT_FONT_MAX];
static unsigned font_next;          /* round robin victim when the table is full */

static void font_read(u32 addr, u8 *dst, u32 n)
{
    u32 i;

    for (i = 0; i < n; i++) {
        u32 a = addr + i;
        dst[i] = (u8)(nat_peek_u32(a & ~3u) >> (24 - 8 * (a & 3u)));
    }
}

static void font_drop(NatFontEnt *e)
{
    if (e->addr == 0) {
        return;
    }
    nat_foreign_remove(e->glyph);
    nat_foreign_remove(&e->m);
    if (text.bank == &e->m) {
        text.bank = NULL;
        text.glyphs = NULL;
    }
    free(e->m.kern);
    memset(e, 0, sizeof *e);
}

static void font_decode(NatFontEnt *e, u32 addr)
{
    u8 hdr[NL_FONTHDR_SIZE];
    u8 rec[NL_FONTGLYPH_SIZE];
    u32 i, count;

    memset(e, 0, sizeof *e);
    e->addr = addr;
    font_read(addr, hdr, sizeof hdr);
    nl_FontHdr_read(&e->m.hdr, hdr);
    count = e->m.hdr.table_count;
    for (i = 0; i < count; i++) {
        font_read(addr + NL_FONTHDR_SIZE + NL_FONTGLYPH_SIZE * i, rec, sizeof rec);
        nl_FontGlyph_read(&e->glyph[i], rec);
    }
    e->m.glyph = e->glyph;
    e->size = NL_FONTHDR_SIZE + count * NL_FONTGLYPH_SIZE;
    if (e->m.hdr.kerning != 0 && count != 0) {
        u32 rows = addr + e->size;

        e->m.kern = (u8 *)malloc(count * count);
        font_read(rows, e->m.kern, count * count);
        e->m.nkern = rows;
        e->size += count * count;
    }
    nat_foreign_add(addr, NL_FONTHDR_SIZE, &e->m, sizeof e->m, NL_FONTHDR_SIZE, sizeof e->m, "map");
    if (count != 0) {
        nat_foreign_add(addr + NL_FONTHDR_SIZE, count * NL_FONTGLYPH_SIZE, e->glyph, count * (u32)sizeof(NlFontGlyph),
                        NL_FONTGLYPH_SIZE, (u32)sizeof(NlFontGlyph), "map");
    }
}

/* the block's position in the memory: the key of the entries, and where the bytes are read */
static u32 block_position(const void *block)
{
    return block != NULL ? nat_map_n64(block) : 0;
}

static void font_forget_range(u32 addr, u32 size);
static void font_payload_forget(void *payload, u32 size) { font_forget_range(heap_payload_origin(payload), size); }   /* the heap's free hook */

NlFontMetrics *nat_font_bank(const void *block)
{
    unsigned i;
    NatFontEnt *e = NULL;
    u32 n64 = block_position(block);

    if (n64 == 0) {
        return NULL;
    }
    for (i = 0; i < NAT_FONT_MAX; i++) {
        if (font_ent[i].addr == n64) {
            return &font_ent[i].m;
        }
    }
    for (i = 0; i < NAT_FONT_MAX && e == NULL; i++) {
        if (font_ent[i].addr == 0) {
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
        pp_fault("nat_font_bank: no free font entry", n64);
    }
    font_decode(e, n64);
    nat_heap_free_hook_add(font_payload_forget);
    return &e->m;
}

u32 nat_font_bank_n64(const NlFontMetrics *m)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        if (font_ent[i].addr != 0 && &font_ent[i].m == m) {
            return font_ent[i].addr;
        }
    }
    return 0;
}

void nat_font_forget(const void *block, u32 size)
{
    font_forget_range(block_position(block), size);
}

static void font_forget_range(u32 addr, u32 size)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        NatFontEnt *e = &font_ent[i];

        if (e->addr != 0 && e->addr < addr + size && addr < e->addr + e->size) {
            font_drop(e);
        }
    }
}

void nat_font_reset(void)
{
    unsigned i;

    for (i = 0; i < NAT_FONT_MAX; i++) {
        font_drop(&font_ent[i]);
    }
}

/* the header of a font's metrics goes back into the bytes of its block (the block stays the game's memory: a header byte the game changes, the spacing byte,
 * is a byte of the block the memory view and the state compare read) */
void nat_font_header_store(const NlFontMetrics *m)
{
    u32 addr = nat_font_bank_n64(m);
    u8 bytes[NL_FONTHDR_SIZE];
    u32 i;

    if (addr == 0) {
        return;
    }
    nl_FontHdr_write(&m->hdr, bytes);
    for (i = 0; i < NL_FONTHDR_SIZE; i += 4) {
        nat_poke_u32(addr + i, (u32)bytes[i] << 24 | (u32)bytes[i + 1] << 16 | (u32)bytes[i + 2] << 8 | bytes[i + 3]);
    }
}

NlFontMetrics *nat_font_current(void)
{
    u32 addr;

    if (text.bank == NULL) {
        return NULL;
    }
    addr = nat_font_bank_n64(text.bank);
    return addr != 0 ? text.bank : nat_font_bank(text.bank);
}

/* the kerning rows follow the glyph records in the block; each glyph record's `image` word names its row there (the value the original stores: the
 * row's place in the block), written into the record object and into the block's bytes */
NlFontMetrics *nat_font_install(const void *block, s32 force)
{
    NlFontMetrics *bank = nat_font_bank(block);
    s32 i;

    if (force || bank != text.bank) {
        u32 addr = nat_font_bank_n64(bank);
        u32 p;

        text.bank = bank;
        text.glyphs = bank->glyph;
        p = addr + (u32)(bank->hdr.table_count * 12) + NL_FONTHDR_SIZE;
        if (bank->hdr.kerning != 0) {
            for (i = 0; i < bank->hdr.table_count; i++) {
                bank->glyph[i].image = p;
                nat_poke_u32(addr + NL_FONTHDR_SIZE + (u32)i * NL_FONTGLYPH_SIZE, p);
                p += (u32)(s32)bank->hdr.table_count;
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
