/*
 * render_display_list — appends the commands that bind a texture to the display list.
 *
 * Arguments: display-list cursor pointer, texture record, optional rect and
 * clip rectangles, and the palette table. A texture flagged as a display-list
 * image gets a single G_DL to its image. Otherwise the texture is loaded:
 * the tile size masks come from tex_dim_log2 of its width and height (or of
 * the rect extent, minus 5, when a rect is given), the clamp and mirror
 * flags set the cm/mask fields, and a SETTIMG / LOADBLOCK / SETTILE
 * sequence is emitted for each supported format and texel size (one
 * branch per format 0, 2, 4 and 3; a rect makes it a LOADTILE of the rect
 * instead of a LOADBLOCK of the whole texture). When the texture uses a palette
 * (index >= 0, not flagged otherwise) a TLUT load is appended for it. A
 * clip (or, failing that, the rect) is applied as a G_SETTILESIZE (0xF2)
 * built from its x0/y0/x1/y1 shifted down by 3, over the command before the
 * cursor. The updated cursor is written back.
 *
 * ROM: 0x80099BFC (10236 bytes)  render_display_list
 * dc-direct: 0x80087804=render/tex_dim_log2.c, 0x80099B30=render/tex_tlut_load.c
 *
 * Native: the cursor is a GfxCmd pointer (nat_gfx.h), the texture an NlTexture of the loader (nl_objs.h) and the palettes the loader's
 * NlPalette records (24 bytes each in the N64 image); a texel address in a command is the N64 address word of the image.
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_gbi.h"
#include "native/nat_render_glue.h"
#include "native/loaders/nl_objs.h"
#include "rom_calls.h"

#undef render_display_list   /* rom_calls.h names the registry call; this file defines the function */
#undef tex_dim_log2
#undef tex_tlut_load

void render_display_list(GfxCmd **gp, const NlTexture *tex, const DlRect *rect, const DlRect *clip, const NlPalette *palettes);
s32 pp_tex_dim_log2(s32 arg0);
void tex_tlut_load(GfxCmd **gfxp, const NlPalette *palette);

/* the N64 address word of a texel image or display list */
static u32 image_addr(const NlTexture *tex)
{
    return tex->image != NULL ? nat_map_n64(tex->image) : 0;
}

/* the dxt field of a G_LOADBLOCK: 2048 / the line length in 64-bit words, rounded up */
static u32 load_dxt(s32 line_words)
{
    s32 words = line_words > 1 ? line_words : 1;

    return (u32)((2048 + words - 1) / words);
}

void render_display_list(GfxCmd **gp, const NlTexture *tex, const DlRect *rect, const DlRect *clip, const NlPalette *palettes)
{
    GfxCmd *gfx = *gp;
    u16 masks;
    u16 maskt;
    u16 cms;
    u16 cmt;

    if (tex == NULL)
        return;

    if (!(tex->flags & 134217728)) {
        gfx_emit(&gfx, G_DL << 24, image_addr(tex));
    } else {
        if (rect != 0) {
            masks = (u16)(pp_tex_dim_log2(rect->x0 - rect->x1) - 5);
            maskt = (u16)(pp_tex_dim_log2(rect->y0 - rect->y1) - 5);
        } else {
            masks = (u16)pp_tex_dim_log2((s32)tex->width);
            maskt = (u16)pp_tex_dim_log2((s32)tex->height);
        }
        if (tex->flags & 65536) {
            cms = 2;
            masks = 0;
        } else {
            cms = 0;
        }
        cms = (u16)((tex->flags & 262144) ? cms | 1 : (s32)cms);
        if (tex->flags & 131072) {
            cmt = 2;
            maskt = 0;
        } else {
            cmt = 0;
        }
        cmt = (u16)((tex->flags & 524288) ? cmt | 1 : (s32)cmt);
        if (tex->fmt == 0) {
            if (scene_ortho_state != 0) {
                gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0x1001u, 0);
                scene_ortho_state = 0;
            }
            if (tex->siz == 2) {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x100000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x100000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x100000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x100000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x100000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(tex->width * tex->height - 1 < 2047 ? tex->width * tex->height - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width * 2 / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x100000u | ((u32)((tex->width * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            } else {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x180000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x180000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x180000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x180000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x180000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(tex->width * tex->height - 1 < 2047 ? tex->width * tex->height - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width * 4 / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x180000u | ((u32)((tex->width * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            }
        } else
            if (tex->fmt == 2) {
            if (scene_ortho_state != 1) {
                gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0x1001u, 0x8000u);
                scene_ortho_state = 1;
            }
            if (tex->siz == 1) {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x480000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x480000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x480000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x500000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x500000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 1) >> 1) - 1 < 2047 ? ((tex->width * tex->height + 1) >> 1) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x480000u | ((u32)((tex->width + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            } else {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x480000u | ((u32)((tex->width >> 1) - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x480000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x400000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x500000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x500000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 3) >> 2) - 1 < 2047 ? ((tex->width * tex->height + 3) >> 2) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 16) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x400000u | ((u32)(((tex->width >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            }
        } else
            if (tex->fmt == 4) {
            if (scene_ortho_state != 0) {
                gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0x1001u, 0);
                scene_ortho_state = 0;
            }
            if (tex->siz == 1) {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x880000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x880000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x880000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x900000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x900000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 1) >> 1) - 1 < 2047 ? ((tex->width * tex->height + 1) >> 1) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x880000u | ((u32)((tex->width + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            } else {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x880000u | ((u32)((tex->width >> 1) - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x880000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x800000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x900000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x900000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 3) >> 2) - 1 < 2047 ? ((tex->width * tex->height + 3) >> 2) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 16) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x800000u | ((u32)(((tex->width >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            }
        } else
            if (tex->fmt == 3) {
            if (scene_ortho_state != 0) {
                gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0x1001u, 0);
                scene_ortho_state = 0;
            }
            if (tex->siz == 2) {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x700000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u | ((u32)((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x700000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(tex->width * tex->height - 1 < 2047 ? tex->width * tex->height - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width * 2 / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u | ((u32)((tex->width * 2 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            } else
                if (tex->siz == 1) {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x680000u | ((u32)(tex->width - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x680000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x680000u | ((u32)(((rect->x1 >> 5) - (rect->x0 >> 5) + 1 + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x700000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 1) >> 1) - 1 < 2047 ? ((tex->width * tex->height + 1) >> 1) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 8) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x680000u | ((u32)((tex->width + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            } else {
                if (rect != 0) {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x680000u | ((u32)((tex->width >> 1) - 1) & 0xFFF), image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x680000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADTILE << 24 | ((u32)((rect->x0 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), 0x7000000u | ((u32)((rect->x1 >> 5) << 1) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x600000u | ((u32)(((((rect->x1 >> 5) - (rect->x0 >> 5) + 1) >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)((rect->x0 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y0 >> 5) << 2) & 0xFFF), ((u32)((rect->x1 >> 5) << 2) & 0xFFF) << 12 | ((u32)((rect->y1 >> 5) << 2) & 0xFFF));
                } else {
                    gfx_emit(&gfx, G_SETTIMG << 24 | 0x700000u, image_addr(tex));
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x700000u, 0x7000000u | (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_RDPLOADSYNC << 24, 0);
                    gfx_emit(&gfx, G_LOADBLOCK << 24, 0x7000000u | ((u32)(((tex->width * tex->height + 3) >> 2) - 1 < 2047 ? ((tex->width * tex->height + 3) >> 2) - 1 : 2047) & 0xFFF) << 12 | (load_dxt(tex->width / 16) & 0xFFF));
                    gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
                    gfx_emit(&gfx, G_SETTILE << 24 | 0x600000u | ((u32)(((tex->width >> 1) + 7) >> 3) & 0x1FF) << 9, (cmt & 3) << 18 | (maskt & 0xF) << 14 | (cms & 3) << 8 | (masks & 0xF) << 4);
                    gfx_emit(&gfx, G_SETTILESIZE << 24, ((u32)((tex->width - 1) << 2) & 0xFFF) << 12 | ((u32)((tex->height - 1) << 2) & 0xFFF));
                }
            }
        }
    }


    if (clip != NULL) {
        gfx--;
        gfx_emit(&gfx, G_SETTILESIZE << 24 | (u32)(((clip->x0 >> 3) & 0xFFF) << 12) | ((clip->y0 >> 3) & 0xFFF),
                 (u32)(((clip->x1 >> 3) & 0xFFF) << 12) | ((clip->y1 >> 3) & 0xFFF));
    } else if (rect != NULL) {
        gfx--;
        gfx_emit(&gfx, G_SETTILESIZE << 24 | (u32)(((rect->x0 >> 3) & 0xFFF) << 12) | ((rect->y0 >> 3) & 0xFFF),
                 (u32)(((rect->x1 >> 3) & 0xFFF) << 12) | ((rect->y1 >> 3) & 0xFFF));
    }
    if (tex->palette >= 0 && !(tex->flags & 0x20000000u) && palettes != NULL)
        tex_tlut_load(&gfx, &palettes[tex->palette]);
    *gp = gfx;
}

PPRet pp_thunk_render_display_list(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatGlueList list;
    NlTexture tex;
    DlRect rect;
    DlRect clip;
    NlPalette *palettes = NULL;
    s32 palette_count = 0;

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
const PPPortInfo pp_info_render_display_list = { "render_display_list", 0x80099BFCu, "iiiii", 'v', 32, pp_thunk_render_display_list, 'g' };
