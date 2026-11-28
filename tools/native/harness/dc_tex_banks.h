/*
 * dc_tex_banks.h -- the texture banks of the loaded resource slots for the harness (dc-pre: dc_texture_banks_prepare();).
 *
 * texture_tabs[slot].first names the loader's array of NlTexture records (nl_objs.h) of a slot; the state import leaves the member a token because no loader
 * made the array. A function that looks a texture up (pp_MBOX_FindTexture_Err and everything that calls it) searches those arrays, so for every slot with a
 * count the records are decoded here from the words of the case (the big-endian directory entries, 0x24 bytes each; the words the recorded call did not touch
 * are zero) into a host array that is registered in the address map as an array of 0x24-byte records, and the member is pointed at it. A pointer to a record
 * the function stores in the state maps back to the address of the directory entry.
 */
#ifndef DC_TEX_BANKS_H
#define DC_TEX_BANKS_H
#include "../tools/native/harness/nat_ser.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "nat_thunk.h"
#include "native/loaders/nl_objs.h"
#include "../../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

#define DC_TEXTURE_ENTRY_N64 0x24u

/* The pixel data a texture entry names: a pointer the display list commands map back to its N64 address. An address the model holds as bytes of a raw run
 * maps to a host pointer that nat_map_n64 does not know, so the data is a byte view of the address (nat_bytes_view); any other address is the member or object. */
static inline int dc_in_raw(const void *q)
{
    return (const u8 *)q >= nat_raw_store && (const u8 *)q < nat_raw_store + sizeof nat_raw_store;
}

static inline u8 *dc_image_ptr(u32 n64)
{
    u8 *p = (u8 *)nat_map_host(n64);

    /* a word that is no RDRAM address (an entry of a bank past the records the case holds: 0x01000000, 0x58000000) names no pixel data; its token keeps the word */
    if (n64 < 0x80000000u || n64 - 0x80000000u >= GC_RDRAM_SIZE)
        return p;
    if (nat_is_token(p) || dc_in_raw(p))
        return (u8 *)nat_bytes_view(n64, 16);
    return p;
}

int dc_case_exit_word(u32 n64, u32 *val);
int dc_case_kid_result(u32 addr, u32 n, u32 *ret);

/* the host array of `count` directory entries at n64, decoded from the words of the case (once for an address), registered in the address map as an array of
 * 0x24-byte records */
static inline NlTexture *dc_texture_array_make(u32 n64, s32 count, const char *what)
{
    static u32 made_n64[64];
    static NlTexture *made_host[64];
    static unsigned nmade;
    unsigned i, k;
    NlTexture *host;

    for (i = 0; i < nmade; i++)
        if (made_n64[i] == n64)
            return made_host[i];
    host = (NlTexture *)calloc((size_t)count, sizeof *host);
    for (i = 0; i < (unsigned)count; i++) {
        u32 e = n64 + i * DC_TEXTURE_ENTRY_N64;
        u32 w = nt_rd32(e + 0x18);

        for (k = 0; k < 16; k++)
            host[i].name[k] = (char)nt_rd8(e + k);
        host[i].width = nt_rd16(e + 0x10);
        host[i].height = nt_rd16(e + 0x12);
        host[i].siz = nt_rd8(e + 0x14);
        host[i].fmt = nt_rd8(e + 0x15);
        host[i].palette = (s16)nt_rd16(e + 0x16);
        host[i].image = w != 0 ? dc_image_ptr(w) : NULL;
        host[i].flags = nt_rd32(e + 0x1C);
        host[i].spare = nt_rd32(e + 0x20);
    }
    nat_foreign_add(n64, (u32)count * DC_TEXTURE_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, what);
    if (nmade < 64) {
        made_n64[nmade] = n64;
        made_host[nmade++] = host;
    }
    return host;
}

/* The banks: the array a bank names now (the state import left a token) and the one the call makes it name (a loader the replay answers from its recorded words
 * changes the word: the pointer then lands in the array made here). A bank's length is its count word, texture_tabs[slot].count (the loader's TXHD count: the
 * model's arraycount row NlTexture texture_tabs[].first texture_tabs[].count): the case's value, or, where the recorded call did not read it, the value the
 * other recorded calls of the session hold (dc_extent_word), extended over the records the recorded call names (dc_texture_bank_count). A bank with
 * none of these is a gap: no array is made, and the extent log (DC_ARRAY_LOG) says so.
 * Entries the call did not read are zero. `what` is the label of the host array in the address map ("map": the bank only maps pointers, the entries' bytes
 * stay the image's words, which a function that reads them from the image sees). */
/* 1 when the import's object at a bank's first record is an array of at least `count` records: a font refresh lists first + i for the font's pages (text.page_tex),
 * so a single record the import made (the bank's count word was not in the image's bounds) would leave page 1 past the object */
static inline int dc_texture_object_holds(const NlTexture *first, s32 count)
{
    u32 n64;

    return count <= 1 || nat_record_n64(first + (count - 1), &n64);
}

int dc_extent_word(u32 n64, u32 *val);
void nat_ser_extent_note(const char *auth, u32 n64, u32 val, const char *detail);

int dc_case_last_named_in(u32 lo, u32 words_hi, u32 values_hi, u32 stride, u32 *last);

#define DC_FONT_IMAGES 22u          /* the resource ids of the fonts' glyph page images (text_font_set: 22 + font); their metrics are 38 + font */
#define DC_FONTS 16u
#define DC_TEXTURE_BANK_IDS 1024u      /* a texture id is bank << 10 | record: a bank's records an id can name */

/* the start of the loader's next table after n64, below `end` (a texture bank of another slot, or with `any` also a palette or model bank of any slot) */
static inline u32 dc_loader_table_after(u32 n64, u32 end, unsigned slot, int any)
{
    unsigned other, k;

    for (other = 0; other < sizeof texture_tabs / sizeof texture_tabs[0]; other++) {
        const void *tables[3];

        tables[0] = other != slot ? (const void *)texture_tabs[other].first : NULL;
        tables[1] = any && other < sizeof palette_tabs / sizeof palette_tabs[0] ? (const void *)palette_tabs[other].pal : NULL;
        tables[2] = any && other < sizeof model_tabs / sizeof model_tabs[0] ? (const void *)model_tabs[other].ptr : NULL;
        for (k = 0; k < 3; k++) {
            u32 on64;

            if (tables[k] == NULL || tables[k] == NAT_PTR_NONE)
                continue;
            on64 = nat_map_n64(tables[k]);
            if (on64 > n64 && on64 < end)
                end = on64;
        }
    }
    return end;
}

#define DC_RES_BLOCK_HEADER_N64 32u     /* the heap block header in front of a resource slot's payload (Block: magic, next, prev, size, owner, flags) */

/* the N64 address of the payload of resource slot i's block, 0 when the case names none: the slot's data is the payload, or with a sub-type the handle
 * whose word is the payload (bsp_resource_request: heap_handle_alloc for a slot with a kind, heap_alloc without) */
static inline u32 dc_res_block_payload(unsigned i)
{
    u32 data;

    if (res_slots[i].data == NULL || res_slots[i].data == NAT_PTR_NONE)
        return 0;
    data = nat_map_n64(res_slots[i].data);
    if (res_slots[i].sub != 0)
        data = data >= 0x80000000u && data - 0x80000000u < GC_RDRAM_SIZE && (data & 3u) == 0 ? nat_peek_u32(data) : 0;
    return data >= 0x80000000u && data - 0x80000000u < GC_RDRAM_SIZE ? data : 0;
}

/* The bank of resource slot `slot` lies in that slot's heap block (the loader fixes texture_tabs[slot].first up into the block it loaded: nat_res_typed.c), so
 * its records end with the block (the payload and the slot's block_size, when the case names both) and before the header of any other resource slot's block
 * that starts after n64 (heap blocks do not overlap). A font block after a font's texture bank is such a block: the glyph records a text call reads there
 * are the font's, not records of the bank. Returns `end`, or the lower bound these give. */
static inline u32 dc_res_block_bound(u32 n64, u32 end, unsigned slot)
{
    unsigned i;

    for (i = 0; i < sizeof res_slots / sizeof res_slots[0]; i++) {
        u32 payload = dc_res_block_payload(i);

        if (payload == 0)
            continue;
        if (i == slot) {
            if (payload <= n64 && res_slots[i].block_size != 0 && payload + res_slots[i].block_size > n64 && payload + res_slots[i].block_size < end)
                end = payload + res_slots[i].block_size;
        } else if (payload - DC_RES_BLOCK_HEADER_N64 > n64 && payload - DC_RES_BLOCK_HEADER_N64 < end) {
            end = payload - DC_RES_BLOCK_HEADER_N64;
        }
    }
    return end;
}

/* the records of bank `slot`: its count word as the case holds it, else as its session holds it (0: neither holds it), and at least as many as the
 * recorded call names: a call that names records by a pointer into the bank or by an id reads (or stores the address of) records the count word may not
 * cover, and the original reads on there (scene_node_model_draw, poly_record_set index the bank with no test of its count). The records named are the ones
 * from the first to the last that holds a word the call touched, before the loader's next table of any kind (a word of a palette or model bank is that
 * bank's), or that a pointer word the call touched holds (read or stored), before the next texture bank (banks of one kind do not overlap; a pointer past the count may run over
 * the loader's other tables, as the original's index does), within the 1024 records an id can name and the slot's heap block (dc_res_block_bound,
 * dc_case_last_named_in). 0: none of these (a gap). */
static inline s32 dc_texture_bank_count(unsigned slot)
{
    s32 count = texture_tabs[slot].count, named;
    u32 word, n64, ids_end, last;

    if (count == 0 && dc_extent_word(nat_map_n64(&texture_tabs[slot].count), &word))
        count = (s32)word;
    if (count < 0)
        count = 0;
    if (texture_tabs[slot].first == NULL)
        return count;
    if (slot < sizeof res_slots / sizeof res_slots[0] && res_slots[slot].type >= DC_FONT_IMAGES && res_slots[slot].type < DC_FONT_IMAGES + DC_FONTS) {
        /* the glyph pages of a font: text_font_set takes the font's bank from the slot of resource 22 + font, and a refresh lists the header's page
         * count (byte 11 of the font block, resource 38 + font: the file the image holds, dc_font_block.h) of records from its first on */
        unsigned j;

        for (j = 0; j < sizeof res_slots / sizeof res_slots[0]; j++) {
            u32 font = dc_res_block_payload(j);

            if (res_slots[j].type == res_slots[slot].type + DC_FONTS && font != 0 && (s32)nt_rd8(font + 11u) > count)
                count = (s32)nt_rd8(font + 11u);
        }
    }
    n64 = nat_map_n64(texture_tabs[slot].first);
    ids_end = dc_res_block_bound(n64, n64 + DC_TEXTURE_BANK_IDS * DC_TEXTURE_ENTRY_N64, slot);
    if (!dc_case_last_named_in(n64, dc_loader_table_after(n64, ids_end, slot, 1), dc_loader_table_after(n64, ids_end, slot, 0), DC_TEXTURE_ENTRY_N64, &last))
        return count;
    named = (s32)((last - n64) / DC_TEXTURE_ENTRY_N64) + 1;
    if (named <= count)
        return count;
    nat_ser_extent_note("case-named", n64, (u32)named, "dc texture bank: the records the call names past texture_tabs[].count (case or session)");
    return named;
}

/* the host array of `count` records at the bank address n64, when they lie in RDRAM; a count of 0 is a gap (logged) */
static inline NlTexture *dc_texture_bank_make(u32 n64, s32 count, const char *what)
{
    if (count == 0) {
        nat_ser_extent_note("gap", n64, 0, "dc texture bank: texture_tabs[].count is in neither the case nor its session, the call names no record");
        return NULL;
    }
    if (n64 < 0x80000000u || n64 - 0x80000000u + (u32)count * DC_TEXTURE_ENTRY_N64 > GC_RDRAM_SIZE)
        return NULL;
    return dc_texture_array_make(n64, count, what);
}

static inline void dc_texture_banks_prepare_n(const char *what)
{
    unsigned slot;

    for (slot = 0; slot < sizeof texture_tabs / sizeof texture_tabs[0]; slot++) {
        u32 exit_first, exit_count;

        if (texture_tabs[slot].first != NULL) {
            s32 count = dc_texture_bank_count(slot);
            NlTexture *host;

            if ((nat_obj_n64(texture_tabs[slot].first) == 0 || !dc_texture_object_holds(texture_tabs[slot].first, count)) &&
                (host = dc_texture_bank_make(nat_map_n64(texture_tabs[slot].first), count, what)) != NULL)
                texture_tabs[slot].first = host;
        }
        /* the bank the call loads: as many records as the count word holds at the call's exit (the loader stores both words) */
        if (dc_case_exit_word(nat_map_n64(&texture_tabs[slot].first), &exit_first) && exit_first != 0 && exit_first != 0xFFFFFFFFu)
            (void)dc_texture_bank_make(exit_first, dc_case_exit_word(nat_map_n64(&texture_tabs[slot].count), &exit_count) && (s32)exit_count > 0 ?
                                                       (s32)exit_count : dc_texture_bank_count(slot), what);
    }
}

/* the banks of a call that looks textures up */
static inline void dc_texture_banks_prepare(void)
{
    dc_texture_banks_prepare_n("dc texture bank");
}

/* the same, for a function that reads the words of the directory entries (a texture's image address and flags) from the image: the bank only maps
 * pointers ("map": the entries' bytes stay the image's words, which the function's peeks see) */
static inline void dc_texture_banks_map(void)
{
    dc_texture_banks_prepare_n("map");
}

/* The directory entry a blit's info points at, as a host NlTexture decoded from the words of the case: the entries of the banks are made by
 * dc_texture_banks_prepare, any other entry (a bank whose table words the recorded call did not touch) is made here, one 0x24-byte record at its address. */
static inline NlTexture *dc_texture_entry(u32 n64)
{
    NlTexture *host = (NlTexture *)nat_map_host(n64);
    u32 k, w;

    if (!nat_is_token(host) && !dc_in_raw(host))
        return host;
    host = (NlTexture *)calloc(1, sizeof *host);
    for (k = 0; k < 16; k++)
        host->name[k] = (char)nt_rd8(n64 + k);
    host->width = nt_rd16(n64 + 0x10);
    host->height = nt_rd16(n64 + 0x12);
    host->siz = nt_rd8(n64 + 0x14);
    host->fmt = nt_rd8(n64 + 0x15);
    host->palette = (s16)nt_rd16(n64 + 0x16);
    w = nt_rd32(n64 + 0x18);
    host->image = w != 0 ? dc_image_ptr(w) : NULL;
    host->flags = nt_rd32(n64 + 0x1C);
    host->spare = nt_rd32(n64 + 0x20);
    nat_foreign_add(n64, DC_TEXTURE_ENTRY_N64, host, (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture entry");
    return host;
}

/* the texture of every sprite slot of the 2D slot table (input_buffer[].tex, a union with the draw callback of a callback slot, ui_sprites[].flags & 0x80) is the
 * directory entry the slot names: the host entry decoded from the words of the case */

/* the directory entries the answered calls of a texture lookup (callee) returned: made as host entries from the words of the case, so the pointer the answer
 * carries (dc-answer-ptr) is the object at the recorded address */
static inline void dc_answered_texture_entries(u32 callee)
{
    u32 ret, n;

    for (n = 0; dc_case_kid_result(callee, n, &ret); n++)
        if (ret != 0)
            (void)dc_texture_entry(ret);
}

/* the info of every blit of the pool that names a directory entry becomes the host entry */
static inline void dc_blit_pool_infos_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof blits / sizeof blits[0]; i++) {
        const NatForeign *f;
        u32 n64;

        if (blits[i].info == NULL || blits[i].info == NAT_PTR_NONE)
            continue;
        n64 = nat_map_n64(blits[i].info);
        f = nat_foreign_find(n64 & 0x1FFFFFFFu);
        if (f != NULL && f->elem_n64 == DC_TEXTURE_ENTRY_N64)
            continue;                                   /* an entry of a bank made here already */
        if (!nat_is_token(blits[i].info) && !dc_in_raw(blits[i].info)) {
            /* a record the state import made over the entry's bytes (the BlitTexture view of the directory block a heap holds): the game's info is the
             * loader's entry, decoded from the same words */
            NlTexture *host = (NlTexture *)calloc(1, sizeof *host);
            u32 k, w = nt_rd32(n64 + 0x18);

            for (k = 0; k < 16; k++)
                host->name[k] = (char)nt_rd8(n64 + k);
            host->width = nt_rd16(n64 + 0x10);
            host->height = nt_rd16(n64 + 0x12);
            host->siz = nt_rd8(n64 + 0x14);
            host->fmt = nt_rd8(n64 + 0x15);
            host->palette = (s16)nt_rd16(n64 + 0x16);
            host->image = w != 0 ? dc_image_ptr(w) : NULL;
            host->flags = nt_rd32(n64 + 0x1C);
            host->spare = nt_rd32(n64 + 0x20);
            nat_foreign_add(n64, DC_TEXTURE_ENTRY_N64, host, (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture entry");
            blits[i].info = (BlitTexture *)host;
            continue;
        }
        blits[i].info = (BlitTexture *)dc_texture_entry(n64);
    }
}


/* A blit's name is the address of a string of the ROM data; the model keeps that data as words of the host's order where it has members over it, so the
 * bytes a C string read sees there are in the wrong order. The name becomes a byte view of the same N64 address (nat_bytes_view: the bytes as the game reads
 * them, mapped back to the address on export). */
static inline void dc_blit_name_view(Blit *blit)
{
    u32 n64;

    if (blit == NULL || blit->name == NULL || blit->name == NAT_PTR_NONE)
        return;
    n64 = nat_map_n64(blit->name);
    blit->name = (void *)nat_bytes_view(n64, 48);
}

/* the same for every blit of the pool: the names of the blits the case holds are ROM string addresses too, and the functions that update blits look their
 * textures up by them */
static inline void dc_blit_pool_names_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof blits / sizeof blits[0]; i++)
        if (blits[i].name != NULL && blits[i].name != NAT_PTR_NONE && nat_is_token(blits[i].name))
            blits[i].name = (u8 *)nat_bytes_view(nat_map_n64(blits[i].name), 48);
}

/* A directory entry the model keeps as the words of a member (no token: the address lies inside a native block), made a host NlTexture decoded from the
 * words of the case, once for an address. */
static inline NlTexture *dc_texture_entry_decode(u32 n64)
{
    static u32 made_n64[16];
    static NlTexture *made_host[16];
    static unsigned nmade;
    unsigned i;
    NlTexture *host;
    u32 k, w;

    for (i = 0; i < nmade; i++)
        if (made_n64[i] == n64)
            return made_host[i];
    host = (NlTexture *)calloc(1, sizeof *host);
    for (k = 0; k < 16; k++)
        host->name[k] = (char)nt_rd8(n64 + k);
    host->width = nt_rd16(n64 + 0x10);
    host->height = nt_rd16(n64 + 0x12);
    host->siz = nt_rd8(n64 + 0x14);
    host->fmt = nt_rd8(n64 + 0x15);
    host->palette = (s16)nt_rd16(n64 + 0x16);
    w = nt_rd32(n64 + 0x18);
    host->image = w != 0 ? dc_image_ptr(w) : NULL;
    host->flags = nt_rd32(n64 + 0x1C);
    host->spare = nt_rd32(n64 + 0x20);
    nat_foreign_add(n64, DC_TEXTURE_ENTRY_N64, host, (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture entry");
    if (nmade < 16) {
        made_n64[nmade] = n64;
        made_host[nmade++] = host;
    }
    return host;
}

/* the texture names of a table of blit descriptors are addresses of ROM strings too: byte views of the same addresses (see dc_blit_name_view) */
static inline void dc_blit_descs_view(BlitDescriptor *desc, unsigned count)
{
    unsigned i;

    for (i = 0; i < count; i++)
        if (desc[i].texname != NULL && desc[i].texname != NAT_PTR_NONE && nat_is_token(desc[i].texname))
            desc[i].texname = (u8 *)nat_bytes_view(nat_map_n64(desc[i].texname), 48);
}

/* the glyph page textures of the text state are directory entries of the font's bank too: a token or raw run pointer (no heap holds the entry) becomes the host
 * entry decoded from the words of the case; a word into a heap the case builds also becomes the entry decoded from the case's words (as the sprite slot
 * textures): the import's record there need not lie on the directory's 0x24-byte grid (a page past the bank's first: the 3D main menu's second glyph page
 * read the name bytes of its neighbour as its width, height and image) */
static inline void dc_text_pages_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof text.page_tex / sizeof text.page_tex[0]; i++) {
        if (text.page_tex[i] == NULL || text.page_tex[i] == NAT_PTR_NONE)
            continue;
        if (nat_is_token(text.page_tex[i]) || dc_in_raw(text.page_tex[i]))
            text.page_tex[i] = dc_texture_entry(nat_map_n64(text.page_tex[i]));
        else
            text.page_tex[i] = dc_texture_entry_decode(nat_map_n64(text.page_tex[i]));
    }
}

/* the texture of every sprite slot of the 2D slot table (input_buffer[].tex, a union with the draw callback of a callback slot, ui_sprites[].flags & 0x80) is the
 * directory entry the slot names: a token or a pointer into a block of the model that holds the entry's words (the same as the glyph page textures) */
static inline void dc_input_buffer_tex_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof input_buffer / sizeof input_buffer[0]; i++) {
        NlTexture *t = input_buffer[i].tex;

        if (i < sizeof ui_sprites / sizeof ui_sprites[0] && (ui_sprites[i].flags & 0x80u))
            continue;
        if (t == NULL || t == NAT_PTR_NONE)
            continue;
        if (nat_is_token(t) || dc_in_raw(t))
            input_buffer[i].tex = dc_texture_entry(nat_map_n64(t));
        else
            input_buffer[i].tex = dc_texture_entry_decode(nat_map_n64(t));
    }
}

/* model_tabs[bank].ptr names the loader's array of NlModel records (OBHD, 0x58 bytes each) of a slot, a token after the state import. A lookup by name
 * (res_record_find_by_name) searches those arrays, model_record_f10_get reads the bounding radius: for every bank with a count the record names, format words and radii are decoded here from the words of the
 * case (the words the recorded call did not touch are zero) into a host array registered in the address map as an array of 0x58-byte records. */
#define DC_MODEL_ENTRY_N64 0x58u

static inline void dc_model_banks_prepare(void)
{
    unsigned bank, k;

    for (bank = 0; bank < sizeof model_tabs / sizeof model_tabs[0]; bank++) {
        u32 n64, i;
        s32 count = model_tabs[bank].count;
        NlModel *host;

        if (model_tabs[bank].ptr == NULL || count <= 0 || count > 8192 || nat_obj_n64(model_tabs[bank].ptr) != 0)
            continue;
        n64 = nat_map_n64(model_tabs[bank].ptr);
        host = (NlModel *)calloc((size_t)count, sizeof *host);
        for (i = 0; i < (u32)count; i++) {
            u32 e = n64 + i * DC_MODEL_ENTRY_N64;

            for (k = 0; k < 12; k++)
                host[i].name[k] = (char)nt_rd8(e + k);
            host[i].fmt = nt_rd32(e + 0x0C);
            {   /* the bounding radius (model_record_f10_get reads it) */
                u32 w = nt_rd32(e + 0x10);

                memcpy(&host[i].radius, &w, 4);
            }
            host[i].spare = nt_rd16(e + 0x14);
            host[i].nlevels = (s16)nt_rd16(e + 0x16);
        }
        nat_foreign_add(n64, (u32)count * DC_MODEL_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_MODEL_ENTRY_N64, (u32)sizeof *host, "dc model bank");
        model_tabs[bank].ptr = host;
    }
}

/* palette_tabs[bank].pal names the loader's array of NlPalette records (PLHD, 0x18 bytes each) of a slot, a token after the state import. For every bank
 * with a count the records are decoded here from the words of the case into a host array registered in the address map as an array of 0x18-byte
 * records; a record's colour data is the byte view of the address its word holds (the halfwords the game reads big-endian). */
#define DC_PALETTE_ENTRY_N64 0x18u

/* the byte view of a palette record's colour data, one per address: records that name the same colours (and the image ui_palette_set loaded last) hold the
 * same pointer, as they do in the game, where the palette cache compares pointers */
static inline u8 *dc_colors_view(u32 n64)
{
    static u32 made_n64[256];
    static u8 *made_view[256];
    static unsigned nmade;
    unsigned i;
    u8 *v;

    if (n64 == 0)
        return NULL;
    for (i = 0; i < nmade; i++)
        if (made_n64[i] == n64)
            return made_view[i];
    v = (u8 *)nat_bytes_view(n64, 512);
    if (nmade < 256) {
        made_n64[nmade] = n64;
        made_view[nmade++] = v;
    }
    return v;
}

static inline void dc_palette_banks_prepare(void)
{
    unsigned bank, k;

    for (bank = 0; bank < sizeof palette_tabs / sizeof palette_tabs[0]; bank++) {
        u32 n64, i;
        s32 count = palette_tabs[bank].count;
        NlPalette *host;

        if (palette_tabs[bank].pal == NULL || count <= 0 || count > 8192 || nat_obj_n64(palette_tabs[bank].pal) != 0)
            continue;
        n64 = nat_map_n64(palette_tabs[bank].pal);
        host = (NlPalette *)calloc((size_t)count, sizeof *host);
        for (i = 0; i < (u32)count; i++) {
            u32 e = n64 + i * DC_PALETTE_ENTRY_N64;
            u32 w = nt_rd32(e + 0x14);

            for (k = 0; k < 16; k++)
                host[i].name[k] = (char)nt_rd8(e + k);
            host[i].first = nt_rd8(e + 0x10);
            host[i].last = nt_rd8(e + 0x11);
            host[i].spare = nt_rd16(e + 0x12);
            host[i].colors = dc_colors_view(w);
        }
        nat_foreign_add(n64, (u32)count * DC_PALETTE_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_PALETTE_ENTRY_N64, (u32)sizeof *host, "dc palette bank");
        palette_tabs[bank].pal = host;
    }
}

/* the palette records the textured sprite slots of the 2D slot table take from the banks (ui_frame_draw): a slot without a palette record of its own takes
 * record tex->palette of the bank of its model (model >> 10), or the bank's first record for a format other than 0 and 3. The recorded call reads the bank's
 * pointer word but not its count (the first path), so a bank dc_palette_banks_prepare left alone (count word 0), or that the import made shorter than the
 * slots index (its count word in neither the case nor its session: a single record), is decoded here as far as the slots index it. */
static inline void dc_input_buffer_palettes_view(void)
{
    s32 need[sizeof palette_tabs / sizeof palette_tabs[0]];
    unsigned i, bank, k;

    for (bank = 0; bank < sizeof need / sizeof need[0]; bank++)
        need[bank] = -1;
    for (i = 0; i < sizeof input_buffer / sizeof input_buffer[0]; i++) {
        const NlTexture *t = input_buffer[i].tex;
        s32 idx;

        if (i < sizeof ui_sprites / sizeof ui_sprites[0] && (ui_sprites[i].flags & 0x80u))
            continue;
        if (t == NULL || t == NAT_PTR_NONE || nat_is_token(t) || input_buffer[i].pal != NULL)
            continue;
        bank = (unsigned)(input_buffer[i].model >> 10);
        idx = t->palette >= 0 ? t->palette : (t->fmt != 0 && t->fmt != 3 ? 0 : -1);
        if (bank < sizeof need / sizeof need[0] && idx > need[bank])
            need[bank] = idx;
    }
    for (bank = 0; bank < sizeof need / sizeof need[0]; bank++) {
        NlPalette *host;
        u32 n64, n;

        u32 at;

        if (need[bank] < 0 || palette_tabs[bank].pal == NULL)
            continue;
        if (!(nat_is_token(palette_tabs[bank].pal) || dc_in_raw(palette_tabs[bank].pal)) && nat_record_n64(palette_tabs[bank].pal + need[bank], &at) &&
            at == nat_map_n64(palette_tabs[bank].pal) + (u32)need[bank] * DC_PALETTE_ENTRY_N64)
            continue;                                   /* the import's array holds every record the slots index */
        n64 = nat_map_n64(palette_tabs[bank].pal);
        n = (u32)need[bank] + 1;
        host = (NlPalette *)calloc(n, sizeof *host);
        for (i = 0; i < n; i++) {
            u32 e = n64 + i * DC_PALETTE_ENTRY_N64;
            u32 w = nt_rd32(e + 0x14);

            for (k = 0; k < 16; k++)
                host[i].name[k] = (char)nt_rd8(e + k);
            host[i].first = nt_rd8(e + 0x10);
            host[i].last = nt_rd8(e + 0x11);
            host[i].spare = nt_rd16(e + 0x12);
            host[i].colors = dc_colors_view(w);
        }
        nat_foreign_add(n64, n * DC_PALETTE_ENTRY_N64, host, n * (u32)sizeof *host, DC_PALETTE_ENTRY_N64, (u32)sizeof *host, "dc palette bank");
        palette_tabs[bank].pal = host;
    }
    /* the image whose palette was loaded last (ui_palette_set skips a load of the same image): an address of colour data no member holds is the byte view the
     * records' colours are, so that the same address is the same pointer */
    if (ui_palette_img != NULL && (nat_is_token(ui_palette_img) || dc_in_raw(ui_palette_img)))
        ui_palette_img = dc_colors_view(nat_map_n64(ui_palette_img));
}
#endif
