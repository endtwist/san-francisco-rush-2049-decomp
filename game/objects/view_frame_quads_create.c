/*
 * view_frame_quads_create — creates the four per-view quads and their blit list.
 *
 * For each of four views it looks up a texture, builds a quad from the
 * rectangle in the table at scroll_points (selected by player count, 56 bytes per
 * view, scaled by 1025) and allocates a primitive list into point_lists[i]. When
 * scroll_done[players - 1] is 1 the points are rewritten as shorts. It ends by
 * creating a multi-blit from one of two lists (HUD flag 128 chooses).
 *
 * ROM: 0x800B8374 (732 bytes)
 * Native: the rectangle rows are scroll_points[(players - 1) * 4 + view] (spec), the primitive lists point_lists[view].list (PointList, made at the
 * address of the poly record prim_alloc made), the texture record point_scroll_dims.dims and the flag table frame_quad_flags ((players - 1) * 4 + view) / scroll_done.
 * MBOX_FindTexture_Err and prim_alloc are called directly: the four corners are a local Vec3 array, the texture id the first one writes and the colour word
 * (frame_quad_param, from frame_quad_param) are locals. The multi-blit lists are frame_quad_blits (the default list, and the one HUD flag 128 chooses); the handle frame_quad_blit is a Blit pointer.
 */
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/ptr_placeholders.h"
#include "hud/blit_native.h"
#include "render/poly_native.h"

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */
s32 prim_alloc(s32 active, const Vec3 *vertices, u16 parameter, const u32 *color, u16 flags, s32 indexed);   /* render/prim_alloc.c */

#define QUAD_TEXTURE_NAME "BACKGROUND_SFX" /* the texture of the frame quads */
#define QUAD_LIST_HUD_FLAG 2 /* frame_quad_blits: the two lists back to back; the second is the multi-blit of the frame quads when HUD flag 128 is set */
#define QUAD_LIST_DEFAULT 0

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */

void pp_view_frame_quads_create(void);

/* The list is the view of the polygon record that prim_alloc just filled (the model keeps the record as the header array and four vertex arrays): the
 * view takes the record's present members. */
static void poly_list_sync(PointList *list, s32 record)
{
    s32 k;

    if (record < 0)
        return;
    list->count = POLY_RECORD(record).count;
    list->flags = POLY_RECORD(record).flags;
    list->parameter = POLY_RECORD(record).parameter;
    list->z = POLY_RECORD(record).z;
    for (k = 0; k < 4; k++) {
        const PolyVertex *vertex = poly_vertex(record, k);

        list->vx[k] = vertex->x;
        list->vy[k] = vertex->y;
        list->vz[k] = vertex->z;
        list->x[k] = vertex->s;
        list->y[k] = vertex->t;
        list->color[k] = vertex->color;
    }
}

void pp_view_frame_quads_create(void)
{
    s32 i;
    s32 k;
    f32 scale;
    f32 left;
    f32 top;
    f32 right;
    f32 bottom;
    f32 corner[4][3];
    s16 texture_id = 0;
    u32 color;
    s32 record;
    PointList *list;
    const ScrollPoint *row;

    frame_quad_scale = 1025;
    for (i = 0; i < 4; i++) {
        color = frame_quad_param;
        point_scroll_dims.dims = (ScreenDims *)pp_MBOX_FindTexture_Err(QUAD_TEXTURE_NAME, &texture_id, 0, (s8)(lang.language - 1), 1);
        scale = (f32)frame_quad_scale;
        row = &NAT_AT(scroll_points, (nplayers - 1) * 4 + i);
        right = row->rect[1] * scale;
        bottom = row->rect[3] * scale;
        left = row->rect[0] * scale;
        top = row->rect[2] * scale;
        corner[0][0] = right;  corner[0][1] = bottom;  corner[0][2] = scale;
        corner[1][0] = left;  corner[1][1] = bottom;  corner[1][2] = scale;
        corner[2][0] = left;  corner[2][1] = top;  corner[2][2] = scale;
        corner[3][0] = right;  corner[3][1] = top;  corner[3][2] = scale;
        record = prim_alloc(4, (const Vec3 *)corner, (u16)texture_id, &color, NAT_AT(frame_quad_flags, (nplayers - 1) * 4 + i) | 4624, 1);
        list = (PointList *)nat_obj_at(NAT_SID_PointList, record < 0 ? 0u : nat_map_n64(&NAT_AT(poly_records, record)));
        poly_list_sync(list, record);
        point_lists[i].list = list;
        list->flags = (u16)(list->flags & 32767);
        if (NAT_AT(scroll_done, nplayers - 1) == 1) {
            for (k = 0; k < list->count; k++) {
                NAT_AT(list->x, k) = pp_f2i_s16(NAT_AT(row->xs, k));
                NAT_AT(list->y, k) = pp_f2i_s16(NAT_AT(row->ys, k));
            }
        }
    }
    if (gstate & 128)
        frame_quad_blit = pp_NewMultiBlit(0, 0, &frame_quad_blits[QUAD_LIST_HUD_FLAG], 2);
    else
        frame_quad_blit = pp_NewMultiBlit(0, 0, &frame_quad_blits[QUAD_LIST_DEFAULT], 2);
}
