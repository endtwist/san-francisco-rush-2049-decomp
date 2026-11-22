/*
 * ui_frame_draw — the per-frame draw driver.
 *
 * Resets the draw state, then for each view renders the scene (render_view) and the screen objects, switching the 2D flags, palette, clip rectangle and fade (ui_fade_apply)
 * around textured and filled rectangles, and finally draws the sprite slots of the HUD blit table.
 *
 * ROM: 0x800A04C4 (2720 bytes)
 * dc-direct: 0x8009F058=render/render_view.c, 0x800878E0=frontend/ui_draw_flags_set.c, 0x8008705C=frontend/ui_draw_flags_clear.c, 0x8008A644=frontend/ui_prim_depth_set.c, 0x8008A38C=frontend/ui_fade_apply.c, 0x8008A3E4=frontend/ui_clip_rect_set.c, 0x8008A46C=frontend/ui_fill_rect.c, 0x8008A148=frontend/ui_palette_set.c, 0x80087A08=objects/tex_image_load_emit.c, 0x80087110=render/draw_tex_rect.c
 *
 * Native: the sprite slots are the records of input_buffer (image, palette, position, size, crop; the image and palette words are the N64 addresses
 * of the loader's texture and palette records or colour, which the slot setters store) and ui_sprites (flags, hidden), the textures NlTexture and the
 * palettes NlPalette of the loader (nl_objs.h), the draw state is the 3D list cursor gfxp and the vertex buffer vtx_buffer of the frame. A slot whose
 * flag 0x80 is set holds a function address and an argument instead of an image: that is a computed call through the registry (its targets are the HUD
 * callbacks of the slot setters, outside this unit).
 */
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_gbi.h"
#include "native/nat_gfx3d.h"
#include "native/nat_render_glue.h"
#include "native/nat_scene_emit.h"
#include "native/loaders/nl_objs.h"
#include "rom_calls.h"

#undef ui_frame_draw   /* rom_calls.h names the registry call; this file defines the function */

void ui_frame_draw(s32 arg0);

GfxCmd *scene_emit_first;   /* the span of the main display list the scenes of this frame wrote (nat_scene_emit.h) */
GfxCmd *scene_emit_last;
s32 scene_emit_views;
void render_view(s32 view, const View *eye);
void pp_ui_draw_flags_set(u32 mask);
void pp_ui_draw_flags_clear(u32 mask);
void pp_ui_prim_depth_set(u16 depth);
void pp_ui_fade_apply(u16 arg0);
void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void pp_ui_fill_rect(s32 x0, s32 y0, s32 x1, s32 y1, const u8 *color);
void pp_ui_palette_set(const u8 *img, s32 mode, s32 pal, s32 bank);
void pp_tex_image_load_emit(const u8 *image, u16 type, u16 siz, u16 width, u16 height, u16 uls, u16 ult, u16 lrs, u16 lrt, u16 pal, s32 tile);
void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t);

#define SPRITE_CALLBACK 0x80u       /* flags: the slot is a call (the image word is the function, the palette word its argument) */
#define SPRITE_SIMPLE_PALETTE 0x04u /* flags: draw with the second flag of the 2D state */
#define SPRITE_FLIP_OFF 0x08u       /* flags: the flip state of the 2D draw is off */
#define SPRITE_FLAG_ONE 0x01u       /* flags: bit 0 of the 2D draw state during the slot */
#define TEX_FMT_IA 3u               /* the texel format whose colour is the slot's colour byte */

/* the lighting words of the viewport record the 3D list starts with (the record at viewport_ptr: the ambient light at +0, then the lights of 16 bytes from +8) */
static void viewport_lights_emit(s32 layout)
{
    u32 base = nat_map_n64(viewport_ptr);

    if (layout < 0)
        return;
    switch (layout) {
    case 0:
    case 1:
        gfx_emit(&gfxp, G_MOVEWORD << 24 | 2u << 16, 1 * 24);
        gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | (u32)((1 * 24 + 24) / 8) << 8 | 10u, base + 8 + 0 * 16u);
        gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | (u32)((2 * 24 + 24) / 8) << 8 | 10u, base + 0);
        break;
    case 2:
        gfx_emit(&gfxp, G_MOVEWORD << 24 | 2u << 16, 2 * 24);
        gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | (u32)((1 * 24 + 24) / 8) << 8 | 10u, base + 8 + 0 * 16u);
        gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | (u32)((2 * 24 + 24) / 8) << 8 | 10u, base + 8 + 1 * 16u);
        gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | (u32)((3 * 24 + 24) / 8) << 8 | 10u, base + 0);
        break;
    }
}

/* the palette of a textured slot is set from the slot's palette record, the texture's own palette of its model list, the slot colour (format 3) or the list's first palette */
static void sprite_palette_set(const input_buffer_t *e, const NlTexture *tex)
{
    const NlPalette *pal;

    if (e->pal != 0) {
        pal = (const NlPalette *)nat_map_host(e->pal);
        pp_ui_palette_set(pal->colors, (s32)tex->fmt, (s32)tex->siz, 0);
    } else if (tex->palette >= 0) {
        pal = &NAT_AT(arr_80138670, e->model >> 10).pal[tex->palette];
        pp_ui_palette_set(pal->colors, (s32)tex->fmt, (s32)tex->siz, 0);
    } else if (tex->fmt == TEX_FMT_IA) {
        ui_ia_color[3] = e->color;
        pp_ui_palette_set(ui_ia_color, (s32)tex->fmt, (s32)tex->siz, 0);
    } else if (tex->fmt != 0) {
        if (NAT_AT(arr_80138670, e->model >> 10).count != 0) {
            pal = NAT_AT(arr_80138670, e->model >> 10).pal;
            pp_ui_palette_set(pal->colors, (s32)tex->fmt, (s32)tex->siz, 0);
        }
    }
}

/* one textured slot: the texture is drawn in strips of `lines` rows (a strip must fit the texture memory; a texture that does not tile
 * evenly is loaded as tiles), upside down when the flip state is on */
static void sprite_textured_draw(input_buffer_t *e, const ui_sprites_t *sprite, const NlTexture *tex)
{
    s32 x = e->x;
    s32 y = e->y;
    s32 lines = e->h;
    s32 sw;
    s32 th;
    s32 width;
    s32 tile = 0;
    s32 flip;
    s32 t;

    if (video.height > 240)
        lines = lines + lines;
    pp_ui_clip_rect_set(x, y, x + e->w - 1, y + lines - 1);
    sw = e->unk_1E - e->unk_1A + 1;
    th = e->t1 - e->t0 + 1;
    width = tex->width;
    lines = NAT_AT(arr_8011ED0C, width >> ((4 - tex->siz) & 31));
    if (tex->fmt == 2 || tex->fmt == 5)
        lines = lines >> 1;
    if (lines < 2 || ((15 >> (tex->siz & 31)) & width)) {
        tile = 1;
        if (tex->siz == 0)
            lines = pp_div_s32(4096, tex->width);
        else if (tex->siz == 1 || tex->siz == 2)
            lines = pp_div_s32(2048, tex->width);
        else
            lines = pp_div_s32(1024, tex->width);
    }
    flip = 0;
    if (sprite->flags & SPRITE_FLIP_OFF) {
        pp_ui_draw_flags_clear(8);
    } else {
        flip = 1;
        pp_ui_draw_flags_set(8);
    }
    if (sprite->flags & SPRITE_FLAG_ONE)
        pp_ui_draw_flags_set(1);
    if (e->color == 255)
        pp_ui_draw_flags_clear(32);
    else
        pp_ui_fade_apply(e->color);
    sprite_palette_set(e, tex);
    if (e->t1 >= tex->height)
        e->t1 = (s16)(tex->height - 1);
    t = e->t0 < 0 ? 0 : e->t0;
    if (th < lines)
        lines = th;
    while (t < e->t1) {
        if (e->t1 < t + lines)
            lines = e->t1 - t + 1;
        if (flip) {
            pp_tex_image_load_emit(tex->image, tex->fmt, tex->siz, tex->width, tex->height, 0, (u16)(tex->height - (t + lines)), (u16)(sw - 1), (u16)(tex->height - t - 1), 0, tile);
            pp_draw_tex_rect(x, y, x + sw - 1, y + lines - 1, (s32)e->unk_1A, tex->height - t - lines);
        } else {
            pp_tex_image_load_emit(tex->image, tex->fmt, tex->siz, tex->width, tex->height, 0, (u16)t, (u16)(sw - 1), (u16)(t + lines - 1), 0, tile);
            pp_draw_tex_rect(x, y, x + sw - 1, y + lines - 1, (s32)e->unk_1A, t);
        }
        if (video.height > 240)
            y = y + lines;
        t = t + lines;
        y = y + lines;
    }
    if (sprite->flags & SPRITE_FLAG_ONE)
        pp_ui_draw_flags_clear(1);
}

/* the sprite slots of the HUD blit table */
static void sprites_draw(void)
{
    s32 i;

    for (i = 0; i < ui_801613AC.sprite_count; i++) {
        input_buffer_t *e = &NAT_AT(input_buffer, i);
        const ui_sprites_t *sprite = &NAT_AT(ui_sprites, i);

        if (sprite->hidden)
            continue;
        if (sprite->flags & SPRITE_CALLBACK) {
            if (e->tex != 0)
                pp_call_v(e->tex, "i", "indirect", 1, pp_ai(e->pal));
            continue;
        }
        if (e->mode != 0)
            pp_ui_prim_depth_set((u16)e->mode);
        else
            pp_ui_draw_flags_clear(16);
        if (sprite->flags & SPRITE_SIMPLE_PALETTE)
            pp_ui_draw_flags_set(4);
        else
            pp_ui_draw_flags_clear(4);
        if (e->w == 0 || e->h == 0)
            continue;
        if (e->tex == 0) {
            s32 x1 = e->x + e->w;
            s32 y1 = e->y + e->h;

            if (e->color == 255)
                pp_ui_draw_flags_clear(32);
            else
                pp_ui_fade_apply(e->color);
            pp_ui_clip_rect_set(e->x, e->y, x1 - 1, y1 - 1);
            pp_ui_fill_rect(e->x, e->y, x1, y1, (const u8 *)nat_map_host(e->pal));
            continue;
        }
        sprite_textured_draw(e, sprite, (const NlTexture *)nat_map_host(e->tex));
    }
}

void ui_frame_draw(s32 arg0)
{
    s32 i;

    track_render_8017A4B0.last_palette_table = 0;
    scene_ortho_state = -1;
    gfx_state.last_texture = 0;
    gfx_geometrymode(&gfxp, 131072 | 262144, 0);
    track_render.lookat_count = 0;
    viewport_lights_emit(unk_80140618);
    vtx_cursor = vtx_buffer[NAT_IDX(frameidx, 2)];
    for (i = 0; i < nviews; i++) {
        if (scene_emit_views++ == 0)
            scene_emit_first = gfxp;
        render_view(i, &NAT_AT(views, i));
        scene_emit_last = gfxp;
    }
    gfx_geometrymode(&gfxp, 65536, 0);
    gfx_pipesync(&gfxp);
    gfx_setscissor(&gfxp, 0, 0.0f, 0.0f, (f32)video.width, (f32)video.height);
    gfx_othermode_l(&gfxp, 2, 1, 0u << 2);
    gfx_othermode_h(&gfxp, 20, 2, 0u << 20);
    gfx_othermode_h(&gfxp, 12, 2, 0u << 12);
    if (arg0 != 0)
        return;
    if (video.height > 240)
        pp_ui_draw_flags_set(32768);
    sprites_draw();
}

PPRet pp_thunk_ui_frame_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatScene scene_state;

    nat_scene_open(&scene_state);
    nat_scene_sprites(&scene_state);
    ui_frame_draw((s32)a[0].v.i);
    nat_scene_close(&scene_state);
    return r;
}
const PPPortInfo pp_info_ui_frame_draw = { "ui_frame_draw", 0x800A04C4u, "i", 'v', 32, pp_thunk_ui_frame_draw, 'g' };
