/*
 * render_display_list -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The cursor word, the texture, the rectangles and the palette list are words of the image: the entry makes the display-list cursor over the frame
 * block, the texture and rectangle records and the palette the call will read (native/nat_render_glue.h), runs the function and puts the cursor and
 * the frame block's changes back.
 */
#include "native/nat_render_glue.h"

void render_display_list(GfxCmd **gp, const NlTexture *tex, const DlRect *rect, const DlRect *clip, const NlPalette *palettes);

static PPRet dc_thunk_render_display_list(const PPArg *a)
{
    PPRet r;
    NatGlueList list;
    NlTexture tex;
    DlRect rect;
    DlRect clip;
    NlPalette *palettes = NULL;
    s32 palette_count = 0;

    memset(&r, 0, sizeof r);
    nat_glue_list_open(&list, a[0].v.i);
    if (a[1].v.i == 0) {
        render_display_list(&list.cursor, NULL, NULL, NULL, NULL);
        return r;
    }
    nat_glue_tex(&tex, a[1].v.i);
    if (a[2].v.i != 0)
        nat_glue_rect(&rect, a[2].v.i);
    if (a[3].v.i != 0)
        nat_glue_rect(&clip, a[3].v.i);
    if (a[4].v.i != 0 && tex.palette >= 0) {
        palette_count = tex.palette + 1;
        palettes = (NlPalette *)calloc((size_t)palette_count, sizeof *palettes);
        nat_glue_palette(&palettes[tex.palette], a[4].v.i + 24u * (u32)tex.palette);
    }
    render_display_list(&list.cursor, &tex, a[2].v.i != 0 ? &rect : NULL, a[3].v.i != 0 ? &clip : NULL, a[4].v.i != 0 ? palettes : NULL);
    free(palettes);
    nat_glue_list_close(&list);
    return r;
}
const PPPortInfo dc_info_render_display_list = { "render_display_list", 0x80099BFCu, "iiiii", 'v', 32, dc_thunk_render_display_list, 'g' };
