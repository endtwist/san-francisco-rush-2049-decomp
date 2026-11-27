/*
 * tex_tlut_load -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The function appends six display-list commands at a write pointer and advances it. The generated entry hands it one GfxCmd record (a cell of one
 * object), so the five commands written after the first land outside any record. This entry gives it a contiguous run of commands in a local
 * buffer (nat_gfx.h, NAT_GFX_SPAN is the span a harness copies for one call), then writes each command word to the display list at the address the
 * write pointer word held, and the advanced pointer back into the caller's cell. The palette is the loader's NlPalette made from the record's
 * words (nat_glue_palette, dc_render_glue.h): its colors pointer is the place the table word names, the place gfx_address_of gives that word
 * back for (a byte copy of the 24-byte record would leave the native pointer member, 8 bytes at +0x18, empty).
 */
#include "../tools/native/harness/nat_thunk.h"
#include "dc_render_glue.h"
void tex_tlut_load(GfxCmd **gfxp, const NlPalette *palette);

static PPRet dc_thunk_tex_tlut_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 cell = a[0].v.i;
    u32 list = nt_rd32(cell);
    GfxCmd buf[8];
    GfxCmd *wp = buf;
    NlPalette palette;
    u32 n, k;

    memset(buf, 0, sizeof buf);
    dc_begin();
    nat_glue_palette(&palette, a[1].v.i);
    tex_tlut_load(&wp, &palette);
    dc_end();
    n = (u32)(wp - buf);
    for (k = 0; k < n; k++) {
        nt_wr32(list + 8u * k, buf[k].w0);
        nt_wr32(list + 8u * k + 4u, buf[k].w1);
    }
    if (n)
        nt_wr32(cell, list + 8u * n);
    return r;
}
const PPPortInfo dc_info_tex_tlut_load = { "tex_tlut_load", 0x80099B30u, "ii", 'v', 32, dc_thunk_tex_tlut_load, 'g' };
