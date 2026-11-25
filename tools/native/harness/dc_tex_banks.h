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

static inline void dc_texture_banks_prepare(void)
{
    unsigned slot, k;

    for (slot = 0; slot < sizeof texture_tabs / sizeof texture_tabs[0]; slot++) {
        u32 n64, i;
        s32 count = texture_tabs[slot].count;
        NlTexture *host;

        if (texture_tabs[slot].first == NULL || count < 0 || count > 8192 || nat_obj_n64(texture_tabs[slot].first) != 0)
            continue;
        if (count == 0)     /* a bank whose count word the call did not touch: a pointer into it (first + i) still has the record stride of the directory */
            count = 256;
        n64 = nat_map_n64(texture_tabs[slot].first);
        host = (NlTexture *)calloc((size_t)count, sizeof *host);
        for (i = 0; i < (u32)count; i++) {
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
        texture_tabs[slot].first = host;
    }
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

/* the glyph page textures of the text state are directory entries of the font's bank too */
static inline void dc_text_pages_view(void)
{
    unsigned i;

    for (i = 0; i < sizeof text.page_tex / sizeof text.page_tex[0]; i++)
        if (text.page_tex[i] != NULL && text.page_tex[i] != NAT_PTR_NONE && nat_is_token(text.page_tex[i]))
            text.page_tex[i] = dc_texture_entry(nat_map_n64(text.page_tex[i]));
}

/* model_tabs[bank].ptr names the loader's array of NlModel records (OBHD, 0x58 bytes each) of a slot, a token after the state import. A lookup by name
 * (res_record_find_by_name) searches those arrays: for every bank with a count the record names and format words are decoded here from the words of the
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
            host[i].colors = w != 0 ? (u8 *)nat_bytes_view(w, 512) : NULL;
        }
        nat_foreign_add(n64, (u32)count * DC_PALETTE_ENTRY_N64, host, (u32)count * (u32)sizeof *host, DC_PALETTE_ENTRY_N64, (u32)sizeof *host, "dc palette bank");
        palette_tabs[bank].pal = host;
    }
}
#endif
