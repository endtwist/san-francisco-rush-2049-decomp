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
#include <stdlib.h>
#include "native/nat_thunk.h"
#include "native/loaders/nl_objs.h"

#define DC_TEXTURE_ENTRY_N64 0x24u

int dc_case_exit_word(u32 n64, u32 *val);
int dc_case_kid_result(u32 addr, u32 n, u32 *ret);

/* the host array of `count` directory entries at n64, decoded from the words of the case (once for an address), registered in the address map as an array of
 * 0x24-byte records */
static inline NlTexture *dc_texture_array_make(u32 n64, s32 count)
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
        host[i].image = w != 0 ? (u8 *)nat_map_host(w) : NULL;
        host[i].flags = nt_rd32(e + 0x1C);
        host[i].spare = nt_rd32(e + 0x20);
    }
    nat_foreign_add(n64, (u32)count * DC_TEXTURE_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture bank");
    if (nmade < 64) {
        made_n64[nmade] = n64;
        made_host[nmade++] = host;
    }
    return host;
}

static inline void dc_texture_banks_prepare_n(s32 unread)
{
    unsigned slot;

    for (slot = 0; slot < sizeof texture_tabs / sizeof texture_tabs[0]; slot++) {
        s32 count = texture_tabs[slot].count;
        u32 exit_first;

        if (count > 8192)
            continue;
        if (count < 4)
            count = unread; /* a bank whose count word the call did not read still holds the page textures a font refresh lists (at most 4), or the
                               textures a polygon record names by index (dc_texture_banks_prepare_polys); entries the call did not read are zero */
        /* the array the bank names now (the state import left a token) and the one the call makes it name (a loader the replay answers from its recorded words
         * changes the word: the pointer then lands in the array made here) */
        if (texture_tabs[slot].first != NULL && nat_obj_n64(texture_tabs[slot].first) == 0)
            texture_tabs[slot].first = dc_texture_array_make(nat_map_n64(texture_tabs[slot].first), count);
        if (dc_case_exit_word(nat_map_n64(&texture_tabs[slot].first), &exit_first) && exit_first != 0)
            (void)dc_texture_array_make(exit_first, count);
    }
}

/* the banks of a call that only looks textures up */
static inline void dc_texture_banks_prepare(void)
{
    dc_texture_banks_prepare_n(4);
}

/* the banks of a call that sets textures on polygon records by index (poly_record_set): the entries are indexed past the first few, so a bank of unread count
 * gets 64 entries (a host array registered over 64 * 0x24 bytes of the image: only for calls that touch no other data there) */
static inline void dc_texture_banks_prepare_polys(void)
{
    dc_texture_banks_prepare_n(64);
}

/* The directory entry a blit's info points at, as a host NlTexture decoded from the words of the case: the entries of the banks are made by
 * dc_texture_banks_prepare, any other entry (a bank whose table words the recorded call did not touch) is made here, one 0x24-byte record at its address. */
static inline NlTexture *dc_texture_entry(u32 n64)
{
    NlTexture *host = (NlTexture *)nat_map_host(n64);
    u32 k, w;

    if (!nat_is_token(host))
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
    host->image = w != 0 ? (u8 *)nat_map_host(w) : NULL;
    host->flags = nt_rd32(n64 + 0x1C);
    host->spare = nt_rd32(n64 + 0x20);
    nat_foreign_add(n64, DC_TEXTURE_ENTRY_N64, host, (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture entry");
    return host;
}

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

    for (i = 0; i < sizeof blits / sizeof blits[0]; i++)
        if (blits[i].info != NULL && blits[i].info != NAT_PTR_NONE && nat_is_token(blits[i].info))
            blits[i].info = (BlitTexture *)dc_texture_entry(nat_map_n64(blits[i].info));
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
    host->image = w != 0 ? (u8 *)nat_map_host(w) : NULL;
    host->flags = nt_rd32(n64 + 0x1C);
    host->spare = nt_rd32(n64 + 0x20);
    nat_foreign_add(n64, DC_TEXTURE_ENTRY_N64, host, (u32)sizeof *host, DC_TEXTURE_ENTRY_N64, (u32)sizeof *host, "dc texture entry");
    if (nmade < 16) {
        made_n64[nmade] = n64;
        made_host[nmade++] = host;
    }
    return host;
}

/* the glyph page textures of the text state are directory entries of the font's bank too (a token, or a pointer into a block of the model that holds the
 * entry's words) */
static inline void dc_text_pages_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof text.page_tex / sizeof text.page_tex[0]; i++) {
        if (text.page_tex[i] == NULL || text.page_tex[i] == NAT_PTR_NONE)
            continue;
        if (nat_is_token(text.page_tex[i]))
            text.page_tex[i] = dc_texture_entry(nat_map_n64(text.page_tex[i]));
        else
            text.page_tex[i] = dc_texture_entry_decode(nat_map_n64(text.page_tex[i]));
    }
}
#endif
