/*
 * tex_tlut_load — appends the palette load commands for a palette record.
 *
 * Appends the commands that load a palette to the display list whose write
 * pointer is at `gfxp`, unless the same palette table is already loaded. The
 * record gives the table (colors) and the entry range (first to last). The
 * loaded table is remembered at 0x8017A4B0 and is reloaded anyway while 0x80161430
 * (dl_patch) is non-zero. Six commands are written: G_SETTIMG of the table, tile
 * sync, G_SETTILE at TMEM address 256 + first, load sync, G_LOADTLUT of
 * last - first + 1 entries, pipe sync.
 *
 * Native: the display list is written as GfxCmd words (nat_gfx.h) through the write pointer; the palette record is the loader's NlPalette
 * (nl_objs.h) and the table's address goes into the command as the address word the renderer reads; the remembered table is
 * track_render_8017A4B0.last_palette_table.
 *
 * ROM: 0x80099B30 (204 bytes)
 */
#include "pp_rt.h"
#include "native/nat_gfx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/loaders/nl_objs.h"

void tex_tlut_load(GfxCmd **gfxp, const NlPalette *palette);

/* tex_tlut_load @ 0x80099B30 */
void tex_tlut_load(GfxCmd **gfxp, const NlPalette *palette)
{
    GfxCmd *gfx = *gfxp;
    u32 table = nat_map_n64(palette->colors);

    if ((u32)track_render_8017A4B0.last_palette_table != table || dl_patch != NULL) {
        track_render_8017A4B0.last_palette_table = (s32)table;
        /* G_SETTIMG: the palette table */
        gfx->w0 = (253u << 24) | (0u << 21) | (2u << 19) | ((1 - 1) & 4095u);
        gfx->w1 = table;
        gfx++;
        /* G_RDPTILESYNC */
        gfx->w0 = 232u << 24;
        gfx->w1 = 0;
        gfx++;
        /* G_SETTILE at the palette's TMEM address 256 + first */
        gfx->w0 = (245u << 24) | (0u << 21) | (0u << 19) | (0u << 9) | ((u32)(256 + palette->first) & 511u);
        gfx->w1 = (7u << 24);
        gfx++;
        /* G_RDPLOADSYNC */
        gfx->w0 = 230u << 24;
        gfx->w1 = 0;
        gfx++;
        /* G_LOADTLUT of last - first + 1 entries */
        gfx->w0 = 240u << 24;
        gfx->w1 = (7u << 24) | (((u32)(palette->last - palette->first + 1 - 1) & 1023u) << 14);
        gfx++;
        /* G_RDPPIPESYNC */
        gfx->w0 = 231u << 24;
        gfx->w1 = 0;
        gfx++;
        *gfxp = gfx;
    }
}

/* a word of the image: RDRAM through the state, the caller's emulated frame through its cell */
static u32 peek_word(u32 n64)
{
    return n64 >= 0x80800000u ? *nat_cell(n64) : nat_peek_u32(n64);
}

PPRet pp_thunk_tex_tlut_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the display-list write pointer is a word of the image (the renderer's, or the caller's frame): the six commands the function appends
     * are made in a scratch buffer and written to the image at that pointer, and the pointer is advanced by what was written */
    GfxCmd buf[6];
    GfxCmd *write = buf;
    u32 gfx_addr = peek_word(a[0].v.i);
    u32 head = nat_peek_u32(a[1].v.i + 0x10);
    NlPalette palette;
    u32 k;

    memset(&palette, 0, sizeof palette);
    palette.first = (u8)(head >> 24);
    palette.last = (u8)(head >> 16);
    palette.colors = (u8 *)nat_map_host(nat_peek_u32(a[1].v.i + 0x14));
    tex_tlut_load(&write, &palette);
    for (k = 0; k < (u32)(write - buf); k++) {
        nat_poke_u32(gfx_addr + 8 * k, buf[k].w0);
        nat_poke_u32(gfx_addr + 8 * k + 4, buf[k].w1);
    }
    if (write != buf)
        nat_poke_u32(a[0].v.i, gfx_addr + 8 * (u32)(write - buf));
    return r;
}
const PPPortInfo pp_info_tex_tlut_load = { "tex_tlut_load", 0x80099B30u, "ii", 'v', 32, pp_thunk_tex_tlut_load, 'g' };
