/*
 * render_view — draws one camera view into the display list.
 *
 * Arguments: view index and the eye record. Sets up the view and then
 * emits it in this order: the scenery cull for the view (0x8009EBC0); the
 * viewport (the camera's scale and translation, doubled and quadrupled for
 * the RSP) and the scissor from the camera record; fog colour and the
 * fog multiplier/offset from the camera's min and max; the projection
 * (guOrtho when the camera is orthographic, otherwise guPerspective with the
 * fov in degrees); the look-at matrix (flipped when mirror_b is set, and
 * rebuilt from the camera when mirror_a is set), whose rotation is
 * also scaled by the view scale when that is not 1 and converted to a fixed-point
 * Mtx; and an identity matrix. The scene walk (0x8009DD88) then draws
 * the main scene root, followed by the list of 88-byte
 * poly records that are flagged for this view (flag bit 1<<view),
 * each emitted as a filled rectangle, a textured quad or a vertex list
 * according to its flags and the fog state, and finally the two extra scene
 * roots (each with its own flag in scene_extra).
 *
 * ROM: 0x8009F058 (5228 bytes)
 * dc-direct: 0x8009EBC0=track/trk_scenery_cull.c, 0x8009DD88=render/scene_walk.c, 0x80099BFC=render/render_display_list.c, 0x80008BB4=runtime/shims/gen/guOrtho.c, 0x80008E50=runtime/shims/gen/guPerspective.c, 0x80008EB0=runtime/shims/gen/guLookAtF.c, 0x8000941C=runtime/shims/gen/guMtxIdent.c, 0x8008D6B0=math/mat3_copy.c, 0x8009EA68=math/mat3_rotate_z.c, 0x8009E820=math/vec3_mul_mat3.c, 0x8009E8B4=math/mtx_rot_to_fixed.c, 0x8009E9D8=camera/billboard_yaw_mtx.c
 *
 * Native: the camera is the arr_8017A510 record of the view, the eye a View record, the display list is written through the cursor gfxp into the
 * frame block (gfx_frame.block is its head: the viewport, vertex, projection, look-at and identity matrices of the view), the poly records are
 * poly_records / poly_vertices_k (poly_native.h), the vertices of the poly list go into the vertex buffer vtx_buffer through vtx_cursor, and a
 * command's address word is the N64 address of the object it names (nat_map_n64). A poly record's texture is a record of the texture table of its list.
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
#include "native/loaders/nl_objs.h"
#include "poly_native.h"
#include "scene_native.h"
#include "rom_calls.h"

#undef render_view   /* rom_calls.h names the registry call; this file defines the function */
#undef scene_walk
#undef render_display_list
#undef guOrtho
#undef guPerspective
#undef guLookAtF
#undef guMtxIdent
#undef mat3_copy
#undef mat3_rotate_z
#undef vec3_mul_mat3
#undef mtx_rot_to_fixed
#undef billboard_yaw_mtx

void render_view(s32 view, const View *eye);
s32 trk_scenery_cull(s32 vp, const f32 *pos, s32 force_all);
s32 scene_walk(GfxCmd **gp, const ModelRec *parent, ModelRec *node, s32 view, s32 count, s32 more_in, s32 flags6, const NlPalette *pal);
void render_display_list(GfxCmd **gp, const NlTexture *tex, const DlRect *rect, const DlRect *clip, const NlPalette *palettes);
void pp_guOrtho(u32 m[16], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void pp_guPerspective(u32 m[16], u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void pp_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
void pp_guMtxIdent(u32 m[16]);
void mat3_copy(const f32 *src, f32 *dst);
void mat3_rotate_z(f32 angle, f32 (*uv)[3]);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
void mtx_rot_to_fixed(const f32 *matrix, u32 *fixed);
void billboard_yaw_mtx(Mtx4F *m);

/* the vertices the poly list of the frame writes (16 bytes each, 3200 per frame block; the original had no bound), output to the RSP, not game state */
VtxRec vtx_buffer[2][GFX3D_VTX_COUNT];

#define POLY_HIDDEN 0x8000u         /* flag: record not drawn */
#define POLY_RECT 0x4000u           /* flag: a filled rectangle between the first two vertices */
#define POLY_DEPTH 0x2000u          /* flag: drawn at the fixed depth z (primitive depth) */
#define POLY_TRI_PAIR 0x1000u       /* flag: the triangles of a record are two fixed triples (0,2,1) and (2,0,3), whatever the view mirror */
#define POLY_TEXTURED 0x400u        /* flag: the texture of the parameter word is bound */
#define POLY_TEX_MODE2 0x200u       /* flag: of a textured record, the second of the two texture modes */
#define POLY_NOFOG 0x100u           /* flag: drawn with the fog off */
#define POLY_CAMERA_SPACE 0x10u     /* flag: the vertices are in camera space (not offset by the eye or rotated) */

/* the other-mode and combine setup a poly record's primitive was last given (the mode variable of the list) */
#define POLY_MODE_NONE (-1)
#define POLY_MODE_FILL 0            /* filled rectangle */
#define POLY_MODE_PLAIN 1           /* untextured vertices */
#define POLY_MODE_TEX2 2            /* textured, flag 0x200 */
#define POLY_MODE_TEX3 3            /* textured, no flag 0x200 */

/* the viewport, the scissor, the fog and the other modes the 3D list starts with */
static void view_state_emit(const arr_8017A510_t *cam, FrameHead *head, s32 view, s32 *depth)
{
    s32 fog_range = (s32)cam->far_clip - (s32)cam->near_clip;

    gfx_emit(&gfxp, G_MOVEMEM << 24 | (u32)((16u - 1) / 8) << 19 | 8u, nat_map_n64(&head->vp[view]));
    gfx_pipesync(&gfxp);
    gfx_setscissor(&gfxp, 0, (f32)(u16)cam->bounds->left, (f32)(u16)cam->bounds->top, (f32)(u16)cam->bounds->right, (f32)(u16)cam->bounds->bottom);
    gfx_emit(&gfxp, G_SETFOGCOLOR << 24, (u32)cam->red << 24 | (u32)cam->green << 16 | (u32)cam->blue << 8 | cam->alpha);
    gfx_emit(&gfxp, G_MOVEWORD << 24 | 8u << 16,
             ((u32)pp_div_s32(500 * 256, fog_range) & 0xFFFFu) << 16 | ((u32)pp_div_s32((500 - (s32)cam->near_clip) * 256, fog_range) & 0xFFFFu));
    gfx_othermode_h(&gfxp, 20, 2, 1u << 20);
    gfx_geometrymode(&gfxp, 0, 65536);
    *depth = -1;
    gfx_othermode_l(&gfxp, 2, 1, 0u << 2);
}

/* one poly record's vertices into the vertex buffer: 0 when a vertex is out of range of the 16-bit vertex coordinates (the record is dropped) */
static s32 poly_vertices(s32 record, const PolyRecord *poly, const View *camera)
{
    f32 v[3];
    s32 j;

    for (j = 0; j < poly->count; j++) {
        const PolyVertex *src = poly_vertex(record, j);
        VtxRec *dst = &vtx_cursor[j];

        if (!(poly->flags & POLY_CAMERA_SPACE)) {
            v[0] = src->x - camera->pos_24[0] * 16.0f;
            v[1] = src->y - camera->pos_24[1] * 16.0f;
            v[2] = src->z - camera->pos_24[2] * 16.0f;
            if (v[0] <= -32768.0f || 32768.0f <= v[0] || v[1] <= -32768.0f || 32768.0f <= v[1] || v[2] <= -32768.0f || 32768.0f <= v[2])
                return 0;
        } else {
            vec3_mul_mat3(&src->x, v, camera->rot_0);
        }
        dst->ob[0] = pp_f2i_s16(v[0]);
        dst->ob[1] = pp_f2i_s16(v[1]);
        dst->ob[2] = pp_f2i_s16(v[2]);
        dst->tc[0] = src->s;
        dst->tc[1] = src->t;
        dst->color[0] = (u8)(src->color >> 24);
        dst->color[1] = (u8)(src->color >> 16);
        dst->color[2] = (u8)(src->color >> 8);
        dst->color[3] = (u8)src->color;
    }
    return 1;
}

/* the combine and other-mode commands of a textured record's mode, with or without fog */
static void poly_texture_mode(s32 mode, s32 fog)
{
    switch (mode) {
    case POLY_MODE_FILL:
        gfx_othermode_l(&gfxp, 3, 29, 5259840u);
        gfx_emit(&gfxp, G_SETCOMBINE << 24 | 16777215u, 4294833915u);
        break;
    case POLY_MODE_PLAIN:
        if (!fog) {
            gfx_othermode_l(&gfxp, 3, 29, 5261904u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 16777215u, 4294867260u);
        } else {
            gfx_othermode_l(&gfxp, 3, 29, 3356510832u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 16777215u, 4294866488u);
        }
        break;
    case POLY_MODE_TEX2:
        if (!fog) {
            gfx_othermode_l(&gfxp, 3, 29, 5261936u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 1185828u, 4281597951u);
        } else {
            gfx_othermode_l(&gfxp, 3, 29, 3356510800u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 1185791u, 4294966840u);
        }
        break;
    case POLY_MODE_TEX3:
        if (!fog) {
            gfx_othermode_l(&gfxp, 3, 29, 5259840u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 1185828u, 4281597951u);
        } else {
            gfx_othermode_l(&gfxp, 3, 29, 3356508736u);
            gfx_emit(&gfxp, G_SETCOMBINE << 24 | 1185791u, 4294966840u);
        }
        break;
    }
}

/* the triangle commands of a record of `count` vertices (a vertex index is doubled in a command): winding of the camera space, the mirrored view or the normal */
static void poly_triangles(const PolyRecord *poly)
{
    if (poly->flags & POLY_TRI_PAIR) {
        gfx_emit(&gfxp, G_TRI2 << 24 | (u32)(0 * 2) << 16 | (u32)(2 * 2) << 8 | (u32)(1 * 2), (u32)(2 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(1 * 2));
        if (poly->count >= 4)
            gfx_emit(&gfxp, G_TRI2 << 24 | (u32)(2 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(3 * 2), (u32)(0 * 2) << 16 | (u32)(2 * 2) << 8 | (u32)(3 * 2));
    } else if (mirror_b.unk_0_0) {
        if (poly->count == 3)
            gfx_emit(&gfxp, G_TRI1 << 24 | (u32)(1 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(2 * 2), 0);
        else
            gfx_emit(&gfxp, G_TRI2 << 24 | (u32)(1 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(2 * 2), (u32)(0 * 2) << 16 | (u32)(3 * 2) << 8 | (u32)(2 * 2));
    } else {
        if (poly->count == 3)
            gfx_emit(&gfxp, G_TRI1 << 24 | (u32)(2 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(1 * 2), 0);
        else
            gfx_emit(&gfxp, G_TRI2 << 24 | (u32)(2 * 2) << 16 | (u32)(0 * 2) << 8 | (u32)(1 * 2), (u32)(0 * 2) << 16 | (u32)(2 * 2) << 8 | (u32)(3 * 2));
    }
}

/* the fog on or off for the records that follow (commands of the geometry mode, a pipe sync and the other mode high word) */
static void poly_fog_set(s32 fog)
{
    if (!fog) {
        gfx_geometrymode(&gfxp, 65536, 0);
        gfx_pipesync(&gfxp);
        gfx_othermode_h(&gfxp, 20, 2, 0u << 20);
    } else {
        gfx_geometrymode(&gfxp, 0, 65536);
        gfx_pipesync(&gfxp);
        gfx_othermode_h(&gfxp, 20, 2, 1u << 20);
    }
}

/* the poly records flagged for the view */
static void poly_list_draw(const View *camera, s32 view, s32 *depth)
{
    s32 fog = 1;
    s32 mode = POLY_MODE_NONE;
    s32 i;

    for (i = 0; i < prim_pool.count; i++) {
        PolyRecord *poly = &POLY_RECORD(i);

        if (poly->flags & POLY_HIDDEN)
            continue;
        if (!(poly->flags & (1u << view)))
            continue;
        if (poly->count == 0)
            continue;
        gfx_pipesync(&gfxp);
        if (poly->flags & POLY_DEPTH) {
            if (*depth < 0) {
                gfx_othermode_l(&gfxp, 2, 1, 1u << 2);
                if (*depth != poly->z)
                    gfx_emit(&gfxp, G_SETPRIMDEPTH << 24, ((u32)poly->z & 0xFFFFu) << 16);
                *depth = poly->z;
            }
        } else if (*depth >= 0) {
            *depth = -1;
            gfx_othermode_l(&gfxp, 2, 1, 0u << 2);
        }
        if (poly->flags & POLY_RECT) {
            const PolyVertex *first = poly_vertex(i, 0);
            const PolyVertex *second = poly_vertex(i, 1);

            if (mode != POLY_MODE_FILL) {
                mode = POLY_MODE_FILL;
                poly_texture_mode(POLY_MODE_FILL, 0);
            }
            gfx_emit(&gfxp, G_SETPRIMCOLOR << 24, first->color);
            gfx_emit(&gfxp, G_FILLRECT << 24 | ((u32)pp_f2i_s16(second->y) & 0x3FFu) << 2 | ((u32)pp_f2i_s16(second->x) & 0x3FFu) << 14,
                     ((u32)pp_f2i_s16(first->y) & 0x3FFu) << 2 | ((u32)pp_f2i_s16(first->x) & 0x3FFu) << 14);
            gfx_pipesync(&gfxp);
            continue;
        }
        if (!poly_vertices(i, poly, camera))
            continue;
        if ((poly->flags & POLY_NOFOG) && fog) {
            fog = 0;
            mode = POLY_MODE_NONE;
            poly_fog_set(0);
        } else if (!(poly->flags & POLY_NOFOG) && !fog) {
            fog = 1;
            mode = POLY_MODE_NONE;
            poly_fog_set(1);
        }
        if (fog)
            gfx_emit(&gfxp, G_SETPRIMCOLOR << 24, poly_vertex(i, 0)->color);
        if (poly->flags & POLY_TEXTURED) {
            s32 list = poly->parameter >> 10;
            NlTexture *tex = &NAT_AT(arr_80151AE8, list).first[poly->parameter & 1023];

            if (nat_map_n64(tex) != gfx_state.last_texture) {
                render_display_list(&gfxp, tex, NULL, NULL, NAT_AT(arr_80138670, list).pal);
                gfx_state.last_texture = nat_map_n64(tex);
            }
            if (poly->flags & POLY_TEX_MODE2) {
                if (mode != POLY_MODE_TEX2) {
                    mode = POLY_MODE_TEX2;
                    poly_texture_mode(POLY_MODE_TEX2, fog);
                }
            } else if (mode != POLY_MODE_TEX3) {
                mode = POLY_MODE_TEX3;
                poly_texture_mode(POLY_MODE_TEX3, fog);
            }
        } else if (mode != POLY_MODE_PLAIN) {
            mode = POLY_MODE_PLAIN;
            poly_texture_mode(POLY_MODE_PLAIN, fog);
        }
        gfx_emit(&gfxp, G_VTX << 24 | ((u32)poly->count & 0xFFu) << 12 | ((u32)(0 + poly->count) & 0x7Fu) << 1, nat_map_n64(vtx_cursor));
        vtx_cursor += poly->count;
        poly_triangles(poly);
    }
    if (scene_ortho_state != 1) {
        gfx_othermode_h(&gfxp, 14, 2, 2u << 14);
        scene_ortho_state = 1;
    }
    if (*depth >= 0)
        gfx_othermode_l(&gfxp, 2, 1, 0u << 2);
    if (!fog)
        poly_fog_set(1);
}

/* the scene chain of one extra root, drawn alone (only the nodes its filter flag marks) */
static void extra_root_draw(s32 root, s32 view, s16 *filter_a, s16 *filter_b, s32 a, s32 b)
{
    *filter_a = (s16)a;
    *filter_b = (s16)b;
    scene_walk(&gfxp, NULL, &NAT_AT(models, root), view, 0, 1, 0, NULL);
    scene_ortho_state = -1;
    gfx_state.last_texture = 0;
}

void render_view(s32 view, const View *eye)
{
    arr_8017A510_t *cam = &NAT_AT(arr_8017A510, view);
    View *camera = &NAT_AT(views, view);
    FrameHead *head = (FrameHead *)gfx_frame.block;
    f32 m3[3][3];
    u16 persp_norm;
    s32 depth;
    s32 i;

    trk_scenery_cull(view, eye->pos_24, 0);
    if (cam->first == NULL)
        pp_fault("render_view: the view has no viewport record", (u32)view);
    memcpy(&head->vp[view], cam->first, sizeof head->vp[view]);
    head->vp[view].scale[0] = (s16)(pp_f2i_s16(cam->w) * 2);
    head->vp[view].scale[1] = (s16)(pp_f2i_s16(cam->h) * 2);
    head->vp[view].translate[0] = (s16)(pp_f2i_s16(cam->nearz) * 4);
    head->vp[view].translate[1] = (s16)(pp_f2i_s16(cam->farz) * 4);
    view_state_emit(cam, head, view, &depth);
    if (scene_ortho_state != 1) {
        gfx_othermode_h(&gfxp, 14, 2, 2u << 14);
        scene_ortho_state = 1;
    }
    if (cam->ortho) {
        pp_guOrtho(head->proj[view].w, -cam->w * 0.5f, cam->w * 0.5f, -cam->h * 0.5f, cam->h * 0.5f, cam->near * 16.0f, cam->fog * 16.0f, 1.0f);
    } else {
        pp_guPerspective(head->proj[view].w, &persp_norm, cam->fovy * 57.295776f, cam->aspect, cam->near * 16.0f, cam->fog * 16.0f, 1.0f);
        gfx_emit(&gfxp, G_MOVEWORD << 24 | 14u << 16, persp_norm);
    }
    gfx_emit(&gfxp, G_MTX << 24 | (u32)((64u - 1) / 8) << 19 | (u32)((4 | 2 | 0) ^ 1), nat_map_n64(&head->proj[view]));
    if (mirror_a) {
        mat3_copy(camera->rot_0, &m3[0][0]);
        mat3_rotate_z(3.1415927f, m3);
        if (mirror_b.unk_0_0) {
            m3[2][0] = m3[2][0] * -1.0f;
            m3[1][0] = m3[1][0] * -1.0f;
        }
        pp_guLookAtF((f32 (*)[4])look_mtx.f, 0.0f, 0.0f, 0.0f, -m3[2][0], m3[2][1], m3[2][2], -m3[1][0], m3[1][1], m3[1][2]);
    } else if (mirror_b.unk_0_0) {
        pp_guLookAtF((f32 (*)[4])look_mtx.f, 0.0f, 0.0f, 0.0f, camera->rot_0[6], camera->rot_0[7], camera->rot_0[8], camera->rot_0[3], camera->rot_0[4], camera->rot_0[5]);
    } else {
        pp_guLookAtF((f32 (*)[4])look_mtx.f, 0.0f, 0.0f, 0.0f, -camera->rot_0[6], camera->rot_0[7], camera->rot_0[8], -camera->rot_0[3], camera->rot_0[4], camera->rot_0[5]);
    }
    pp_guLookAtF((f32 (*)[4])view_mtx.f, camera->rot_0[6], camera->rot_0[7], camera->rot_0[8], 0.0f, 0.0f, 0.0f, camera->rot_0[3], camera->rot_0[4], camera->rot_0[5]);
    if (scene_801613B8.view_scale != (f32)1) {
        s32 j;

        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                view_mtx.f[i * 4 + j] = view_mtx.f[i * 4 + j] * scene_801613B8.view_scale;
    }
    billboard_yaw_mtx(&billboard_mtx);
    if (num_humans < 2) {
        head->vtx[view].ob[0] = pp_f2i_s16(view_mtx.f[0 * 4 + 2] * 4.8e2f);
        head->vtx[view].ob[1] = pp_f2i_s16(view_mtx.f[1 * 4 + 2] * 4.8e2f);
        head->vtx[view].ob[2] = pp_f2i_s16(view_mtx.f[2 * 4 + 2] * 4.8e2f);
    } else {
        head->vtx[view].ob[0] = 0;
        head->vtx[view].ob[1] = 0;
        head->vtx[view].ob[2] = 0;
    }
    mtx_rot_to_fixed(look_mtx.f, head->look[view].w);
    gfx_emit(&gfxp, G_MTX << 24 | (u32)((64u - 1) / 8) << 19 | (u32)((4 | 0 | 0) ^ 1), nat_map_n64(&head->look[view]));
    pp_guMtxIdent(head->ident.w);
    if (!mirror_b.unk_0_0)
        head->ident.w[0] = (u32)4294901760u;
    gfx_emit(&gfxp, G_MTX << 24 | (u32)((64u - 1) / 8) << 19 | (u32)((0 | 2 | 0) ^ 1), nat_map_n64(&head->ident));
    dl_patch = NULL;
    scene_extra.root_a_filter = 0;
    scene_extra.root_a = -1;
    scene_extra.root_b_filter = 0;
    scene_extra.root_b = -1;
    if (scene.root >= 0) {
        scene_walk(&gfxp, NULL, &NAT_AT(models, scene.root), view, 0, 1, 0, NULL);
        scene_ortho_state = -1;
        gfx_state.last_texture = 0;
    }
    poly_list_draw(camera, view, &depth);
    if (scene_extra.root_a >= 0)
        extra_root_draw(scene_extra.root_a, view, &scene_extra.root_a_filter, &scene_extra.root_b_filter, 1, 0);
    if (scene_extra.root_b >= 0)
        extra_root_draw(scene_extra.root_b, view, &scene_extra.root_a_filter, &scene_extra.root_b_filter, 0, 1);
}

PPRet pp_thunk_render_view(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatScene scene_state;
    const View *eye = (const View *)nat_map_host(a[1].v.i);

    nat_scene_open(&scene_state);
    render_view((s32)a[0].v.i, eye);
    nat_scene_close(&scene_state);
    return r;
}
const PPPortInfo pp_info_render_view = { "render_view", 0x8009F058u, "ii", 'v', 32, pp_thunk_render_view, 'g' };
