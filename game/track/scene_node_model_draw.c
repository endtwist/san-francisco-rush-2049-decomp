/*
 * scene_node_model_draw — draws a scene node: level-of-detail choice and display list commands.
 *
 * The main function (0x8009C8F0) chooses the model level from the distance to
 * the camera and builds the node's display list: the look-at lights of a node
 * that faces the camera (flag 0x80000), the palette and texture load
 * (tex_tlut_load and render_display_list, shared with the rest of the render
 * chain), the clip, prim and env colours, the G_DL of the level's display list
 * and the state it restores afterwards. Returns 1 when the node was drawn.
 * asin_acos_kernel is the same rational arcsine and arccosine approximation as in game/math.
 *
 * ROM: 0x8009C8F0 (2900 bytes)  scene_node_model_draw
 * dc-direct: 0x80099BFC=render/render_display_list.c, 0x80099B30=render/tex_tlut_load.c, 0x8009C3F8=math/asin_acos_kernel.c, 0x8008E0B8=math/vec3_normalize.c, 0x8009C5E0=camera/gfx_lookat_build.c, 0x800EDDC0=frontend/gfx_frame_begin.c
 *
 * Native: the node and its parent are ModelRec records, the node's textures, palette, rect and clip typed pointers (NlTexture, NlPalette, DlRect),
 * the model of the node an NlModel record of the loader (its levels: texture word, flags, switch distance, display list), the display-list cursor a
 * GfxCmd pointer, the frame block the FrameHead the cursor's list belongs to. The clip rectangle of a node that faces the camera is a local that
 * the node points at until the node is done (the ROM kept it in its frame). The position of a node is read from the transform its obj names.
 * The ROM read a position vector it had not written when `count` was 2 or more and the distance test ran; the vector is zero there.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_gbi.h"
#include "native/nat_gfx3d.h"
#include "native/nat_render_glue.h"
#include "native/loaders/nl_objs.h"
#include "render/scene_native.h"
#include "rom_calls.h"
f32 pp_atan2f(f32 y, f32 x);

#undef scene_node_model_draw   /* rom_calls.h names the registry call; this file defines the function */
#undef render_display_list
#undef tex_tlut_load
#undef vec3_normalize
#undef gfx_lookat_build
#undef asin_acos_kernel

s32 scene_node_model_draw(GfxCmd **gp, const ModelRec *parent, s32 count, s32 flag, ModelRec *node, s32 view, const NlPalette *pal);
void render_display_list(GfxCmd **gp, const NlTexture *tex, const DlRect *rect, const DlRect *clip, const NlPalette *palettes);
void tex_tlut_load(GfxCmd **gfxp, const NlPalette *palette);
f32 asin_acos_kernel(f32 x, s32 flag);
f32 pp_vec3_normalize(f32 *v);
void pp_gfx_lookat_build(GuLookAt *l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

#define NODE_LEVEL_FORCED 4u            /* node flag: the level is the low two bits of the flags */
#define NODE_MEASURE 8u                 /* node flag: always measure the distance */
#define NODE_PRIM_COLOR 8192u           /* node flag: set the prim colour */
#define NODE_ENV_COLOR 16384u           /* node flag: set the env colour */
#define NODE_FACE_CAMERA 524288u        /* node flag: the node faces the camera (look-at lights, a clip rectangle that follows the view direction) */
#define NODE_FADE 2097152u              /* node flag: the prim alpha fades out between 24 and 80 feet */

#define LEVEL_TEXTURE_LOAD 1u           /* level flag: load the node's texture */
#define LEVEL_PALETTE_RELOAD 2u         /* level flag: forget the palette loaded last, load the parent's */
#define LEVEL_PRIM_COLOR 4u             /* level flag: set the prim colour */
#define LEVEL_GEOMETRY 16u              /* level flag: geometry mode bit 0x20000 around the draw */
#define LEVEL_OWN_TEXTURE 32768u        /* level flag: the level names its own texture (tex) */

/* the N64 address word of the display list of level `k` of a model: the list's own address, or the verbatim word of an unused level */
static u32 level_list(const NlModel *model, s32 k)
{
    const NlModelLevel *level = &NAT_AT(model->level, k);

    return level->dl != NULL ? nat_map_n64(level->dl) : level->raw_dl;
}

s32 scene_node_model_draw(GfxCmd **gp, const ModelRec *parent, s32 count, s32 flag, ModelRec *node, s32 view, const NlPalette *pal)
{
    GfxCmd *gfx = *gp;
    const model_tabs_t *list = &NAT_AT(model_tabs, node->id >> 10);
    const NlModel *set;
    const View *camera;
    s32 lod;
    u32 dl;
    s32 drawn = 0;
    const NlPalette *pals;
    u8 alpha;
    f32 offset[3] = { 0.0f, 0.0f, 0.0f };
    f32 x;
    f32 y;
    f32 z;
    DlRect clip_rect;

    if ((s32)(node->id & 1023) >= list->count)
        pp_fault("scene node: model id beyond its list", node->id);
    set = &list->ptr[node->id & 1023];
    lod = set->nlevels - 1;
    if (node->flags & NODE_LEVEL_FORCED) {
        lod = (s32)(node->flags & 3);
        if (lod == 0)
            track_render.last_distance = 0.0f;
        else
            track_render.last_distance = NAT_AT(set->level, lod - 1).dist;
    } else if ((NAT_AT(set->level, lod).dist != 0.0f && !(node->flags & (256u << (view & 31))) && !flag) || (node->flags & NODE_MEASURE)) {
        if (count < 2) {
            camera = &NAT_AT(views, view);
            if (count > 0) {
                offset[0] = xform_pos(parent->obj, 0) + xform_pos(node->obj, 0) - camera->pos_24[0];
                offset[1] = xform_pos(parent->obj, 1) + xform_pos(node->obj, 1) - camera->pos_24[1];
                offset[2] = xform_pos(parent->obj, 2) + xform_pos(node->obj, 2) - camera->pos_24[2];
            } else {
                offset[0] = xform_pos(node->obj, 0) - camera->pos_24[0];
                offset[1] = xform_pos(node->obj, 1) - camera->pos_24[1];
                offset[2] = xform_pos(node->obj, 2) - camera->pos_24[2];
            }
        }
        x = offset[0];
        y = offset[1];
        z = offset[2];
        track_render.last_distance = sqrtf((x * x + y * y) + z * z);
    }
    if (node->flags & (256u << (view & 31)))
        return 0;
    if (NAT_AT(set->level, lod).dist != 0.0f && NAT_AT(set->level, lod).dist * node->scaleA < track_render.last_distance)
        return 0;
    if (node->flags & NODE_LEVEL_FORCED) {
        lod = (s32)(node->flags & 3);
        if (lod >= set->nlevels)
            lod = set->nlevels - 1;
    } else if (lod > 0) {
        while (lod != 0 && track_render.last_distance < NAT_AT(set->level, lod - 1).dist * node->scaleA)
            lod--;
    }
    dl = level_list(set, lod);
    if (dl == 0)
        return 0;
    camera = &NAT_AT(views, view);
    if (node->flags & NODE_FACE_CAMERA) {
        FrameHead *head = (FrameHead *)gfx_frame.block;
        GuLookAt *lights = &NAT_AT(head->la, track_render.lookat_count);
        f32 direction[3];
        f32 yaw;
        f32 pitch;

        pp_gfx_lookat_build(lights, -camera->pos_24[0], camera->pos_24[1], camera->pos_24[2], -track_render.node_obj_pos[0],
                            track_render.node_obj_pos[1], track_render.node_obj_pos[2], 0.0f, 1.0f, 0.0f);
        gfx_emit(&gfx, G_MOVEMEM << 24 | 0x8000Au, nat_map_n64(&lights->l[0]));
        gfx_emit(&gfx, G_MOVEMEM << 24 | 0x8030Au, nat_map_n64(&lights->l[1]));
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFFFFFFu, 0x40000u);
        track_render.lookat_count = (s8)(track_render.lookat_count + 1);
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFEFFFFu, 0);
        gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
        gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0xA01u, 0);
        if (NAT_AT(node->tex, lod) != NULL) {
            gfx_emit(&gfx, G_TEXTURE << 24 | 2, ((u32)(NAT_AT(node->tex, lod)->width << 7) & 0xFFFF) << 16 | ((u32)(NAT_AT(node->tex, lod)->height << 6) & 0xFFFF));
        }
        direction[0] = track_render.node_obj_pos[0] - camera->pos_24[0];
        direction[1] = track_render.node_obj_pos[1] - camera->pos_24[1];
        direction[2] = track_render.node_obj_pos[2] - camera->pos_24[2];
        pp_vec3_normalize(direction);
        yaw = pp_atan2f(direction[0], direction[2]);
        clip_rect.x0 = pp_f2i_u16(-yaw * 1303.7972f + 6144.0f);
        pitch = asin_acos_kernel(direction[1], 0);
        clip_rect.y0 = pp_f2i_u16(-pitch * 1303.7972f + 2048.0f);
        clip_rect.x1 = (u16)(clip_rect.x0 + 4064);
        clip_rect.y1 = (u16)(clip_rect.y0 + 2016);
        node->clip = &clip_rect;
    }
    if (NAT_AT(set->level, lod).flags & LEVEL_GEOMETRY)
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFFFFFFu, 0x20000u);
    if (node->pal != NULL)
        tex_tlut_load(&gfx, node->pal);
    if (NAT_AT(set->level, lod).flags & LEVEL_TEXTURE_LOAD) {
        pals = node->pal != NULL ? NULL : NAT_AT(arr_80138670, node->id >> 10).pal;
        if (NAT_AT(node->tex, lod) != NULL) {
            render_display_list(&gfx, NAT_AT(node->tex, lod), node->rect, node->clip, pals);
        } else if (NAT_AT(set->level, lod).flags & LEVEL_OWN_TEXTURE) {
            u16 own = NAT_AT(set->level, lod).tex;

            render_display_list(&gfx, &NAT_AT(arr_80151AE8, own >> 10).first[own & 1023], node->rect, node->clip, pals);
        }
    } else if (node->clip != NULL) {
        gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)(node->clip->x0 >> 3) & 0xFFF) << 12 | ((u32)(node->clip->y0 >> 3) & 0xFFF),
                 ((u32)(node->clip->x1 >> 3) & 0xFFF) << 12 | ((u32)(node->clip->y1 >> 3) & 0xFFF));
    } else if (node->rect != NULL) {
        gfx_emit(&gfx, G_SETTILESIZE << 24 | ((u32)(node->rect->x0 >> 3) & 0xFFF) << 12 | ((u32)(node->rect->y0 >> 3) & 0xFFF),
                 ((u32)(node->rect->x1 >> 3) & 0xFFF) << 12 | ((u32)(node->rect->y1 >> 3) & 0xFFF));
    }
    if ((NAT_AT(set->level, lod).flags & LEVEL_PRIM_COLOR) || (node->flags & NODE_PRIM_COLOR)) {
        alpha = node->alpha;
        if ((node->flags & NODE_FADE) && track_render.last_distance > 24.0f) {
            if (track_render.last_distance > 8.0e1f)
                alpha = 0;
            else
                alpha = pp_f2i_u8(((f32)(s32)alpha * (8.0e1f - track_render.last_distance)) / 56.0f);
        }
        gfx_emit(&gfx, G_SETPRIMCOLOR << 24, (node->v3C & 0xFFFFFF00u) | alpha);
    }
    if (node->flags & NODE_ENV_COLOR)
        gfx_emit(&gfx, G_SETENVCOLOR << 24, node->texture1);
    gfx_emit(&gfx, G_DL << 24, dl);
    if (scene_ortho_state == 0) {
        gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0x1001u, 0x8000u);
        scene_ortho_state = 1;
    }
    if (NAT_AT(set->level, lod).flags & LEVEL_PALETTE_RELOAD) {
        track_render_8017A4B0.last_palette_table = 0;
        if (pal != NULL)
            tex_tlut_load(&gfx, pal);
    }
    drawn = 1;
    if (node->flags & NODE_FACE_CAMERA) {
        gfx_emit(&gfx, G_RDPPIPESYNC << 24, 0);
        gfx_emit(&gfx, G_SETOTHERMODE_H << 24 | 0xA01u, 0x100000u);
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFFFFFFu, 0x10000u);
        gfx_emit(&gfx, G_TEXTURE << 24 | 2, 0xFFFFFFFFu);
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFBFFFFu, 0);
        node->clip = NULL;
    }
    if (NAT_AT(set->level, lod).flags & LEVEL_GEOMETRY)
        gfx_emit(&gfx, G_GEOMETRYMODE << 24 | 0xFDFFFFu, 0);
    *gp = gfx;
    return drawn;
}

PPRet pp_thunk_scene_node_model_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatScene scene;
    GfxCmd *local = NULL;
    GfxCmd **gp;
    NlPalette pal;
    ModelRec *parent = a[1].v.i != 0 ? (ModelRec *)nat_map_host(a[1].v.i) : NULL;
    ModelRec *node = (ModelRec *)nat_map_host(a[4].v.i);

    nat_scene_open(&scene);
    gp = nat_scene_cursor(a[0].v.i, &local);
    if (a[6].v.i != 0)
        nat_glue_palette(&pal, a[6].v.i);
    r.i = (u32)scene_node_model_draw(gp, parent, (s32)a[2].v.i, (s32)a[3].v.i, node, (s32)a[5].v.i, a[6].v.i != 0 ? &pal : NULL);
    nat_scene_cursor_close(a[0].v.i, &local);
    nat_scene_close(&scene);
    return r;
}
const PPPortInfo pp_info_scene_node_model_draw = { "scene_node_model_draw", 0x8009C8F0u, "iiiiiii", 'i', 32, pp_thunk_scene_node_model_draw, 'g' };
