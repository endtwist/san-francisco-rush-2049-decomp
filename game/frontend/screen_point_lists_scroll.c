/*
 * screen_point_lists_scroll — scrolls the four point lists of the screen background.
 *
 * Moves the points of the four lists (point_lists[slot].list) by the per-list velocities (scroll_points, chosen by the player count nplayers) times
 * the frame time (tick_dt), and wraps points that pass the screen size (point_scroll_dims.dims, in 1/32 pixel: the size shifted left by 5). More than
 * 4 points in a list or a player count outside 1..4 is a fault.
 *
 * A list is a polygon record of the pool (the screen background quads are made by prim_alloc), its points the texture coordinates (s, t) of the
 * record's vertices: the record is named by the address of the list, the points are read and written in the vertex arrays the renderer draws from.
 *
 * ROM: 0x800FC9F8 (1016 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "render/poly_native.h"

/* The four point lists of the screen background (point_lists[slot].list: a count and points with x and y), the screen size record
 * (point_scroll_dims.dims), the per-player-count velocity rows (scroll_points: 4 rows per player count, dx / dy and the point copies xs / ys) and
 * the per-player-count done flag (scroll_done). The points are in 1/32 pixel (size << 5). More than 4 points in a list or a player count outside
 * 1..4 is a fault (NAT_AT): the original wrote the copies past the row. */
/* The point i of the list in record: the s and t of the record's vertex i (more than four points is a fault). */
#define POINT_X(record, i) (poly_vertex(record, i)->s)
#define POINT_Y(record, i) (poly_vertex(record, i)->t)

void pp_screen_point_lists_scroll(void)
{
    s32 slot;
    s32 i;
    PointList *list;
    s32 record;
    s32 count;
    const NlTexture *dims;
    f32 shift[2];
    s32 w;
    s32 h;

    for (slot = 0; slot < 4; slot++) {
        list = point_lists[slot].list;
        if (list != NULL) {
            record = poly_record_of(nat_map_n64(list));
            dims = (const NlTexture *)point_scroll_dims.dims;   /* the texture directory entry view_frame_quads_create found (width and height at +0x10) */
            count = POLY_RECORD(record).count;
            ScrollPoint *row = &NAT_AT(scroll_points, (nplayers - 1) * 4 + slot);

            w = dims->width << 5;
            h = dims->height << 5;
            shift[0] = 0.0f;
            shift[1] = 0.0f;
            for (i = 0; i < count; i++) {
                POINT_X(record, i) = pp_cv_s16((f32)POINT_X(record, i) + (row->dx * tick_dt) * (f32)w);
                POINT_Y(record, i) = pp_cv_s16((f32)POINT_Y(record, i) + (row->dy * tick_dt) * (f32)h);
            }
            for (i = 0; i < count; i++) {
                if (POINT_X(record, i) >= w) {
                    shift[0] = shift[0] - 1.0f;
                }
                if (POINT_X(record, i) <= (-dims->width << 5)) {
                    shift[0] = shift[0] + 1.0f;
                }
                if (POINT_Y(record, i) >= h) {
                    shift[1] = shift[1] - 1.0f;
                }
                if (POINT_Y(record, i) <= h) {
                    shift[1] = shift[1] + 1.0f;
                }
            }
            if (shift[0] == -4.0f) {
                shift[0] = (f32)(-dims->width << 5);
            } else if (shift[0] == 4.0f) {
                shift[0] = (f32)w;
            } else {
                shift[0] = (f32)0;
            }
            if (shift[1] == -4.0f) {
                shift[1] = (f32)(-dims->height << 5);
            } else if (shift[1] == 4.0f) {
                shift[1] = (f32)h;
            } else {
                shift[1] = (f32)0;
            }
            for (i = 0; i < count; i++) {
                POINT_X(record, i) = pp_cv_s16((f32)POINT_X(record, i) + shift[0]);
                POINT_Y(record, i) = pp_cv_s16((f32)POINT_Y(record, i) + shift[1]);
                NAT_AT(row->xs, i) = (f32)POINT_X(record, i);
                NAT_AT(row->ys, i) = (f32)POINT_Y(record, i);
            }
            NAT_AT(scroll_done, nplayers - 1) = 1;
        }
    }
}
