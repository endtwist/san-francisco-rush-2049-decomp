/*
 * screen_point_lists_scroll — scrolls the four point lists of the screen background.
 *
 * Moves the points of the four lists at 0x80114628 by the per-list velocities (0x80114264 table, chosen by the player count 0x80151AD0) times the frame time (0x8002EB94), and wraps points that pass the
 * screen width or height (multiplied by 32).
 *
 * ROM: 0x800FC9F8 (1016 bytes)
 * Native: the point lists, the size record, the velocity rows and the done flags are typed state (heap_types.spec); the thunk makes the list and size record objects (the root pointers are not followed by the importer); more than 4 points in a list (the record holds four) or a player count outside 1..4 is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void pp_screen_point_lists_scroll(void);

/* The four point lists of the screen background (point_lists[slot].list: a count and 20-byte points whose first two halfwords are x and y), the
 * screen size record (point_scroll_dims.dims), the per-player-count velocity rows (scroll_points: 4 rows per player count, dx / dy and the
 * point copies xs / ys) and the per-player-count done flag (scroll_done), all from heap_types.spec. The points are in 1/32 pixel
 * (size << 5). More than 4 points in a list, 64 in the record, or a player count outside 1..4 is a fault (NAT_AT): the original wrote the
 * copies past the row. */
void pp_screen_point_lists_scroll(void)
{
    s32 slot;
    s32 i;
    PointList *list;
    f32 shift[2];
    s32 w;
    s32 h;

    for (slot = 0; slot < 4; slot++) {
        list = point_lists[slot].list;
        if (list != NULL) {
            ScrollPoint *row = &NAT_AT(scroll_points, (nplayers - 1) * 4 + slot);

            w = point_scroll_dims.dims->width << 5;
            h = point_scroll_dims.dims->height << 5;
            shift[0] = 0.0f;
            shift[1] = 0.0f;
            for (i = 0; i < list->count; i++) {
                NAT_AT(list->x, i) = pp_cv_s16((f32)NAT_AT(list->x, i) + (row->dx * tick_dt) * (f32)w);
                NAT_AT(list->y, i) = pp_cv_s16((f32)NAT_AT(list->y, i) + (row->dy * tick_dt) * (f32)h);
            }
            for (i = 0; i < list->count; i++) {
                if (NAT_AT(list->x, i) >= w) {
                    shift[0] = shift[0] - 1.0f;
                }
                if (NAT_AT(list->x, i) <= (-point_scroll_dims.dims->width << 5)) {
                    shift[0] = shift[0] + 1.0f;
                }
                if (NAT_AT(list->y, i) >= h) {
                    shift[1] = shift[1] - 1.0f;
                }
                if (NAT_AT(list->y, i) <= h) {
                    shift[1] = shift[1] + 1.0f;
                }
            }
            if (shift[0] == -4.0f) {
                shift[0] = (f32)(-point_scroll_dims.dims->width << 5);
            } else if (shift[0] == 4.0f) {
                shift[0] = (f32)w;
            } else {
                shift[0] = (f32)0;
            }
            if (shift[1] == -4.0f) {
                shift[1] = (f32)(-point_scroll_dims.dims->height << 5);
            } else if (shift[1] == 4.0f) {
                shift[1] = (f32)h;
            } else {
                shift[1] = (f32)0;
            }
            for (i = 0; i < list->count; i++) {
                NAT_AT(list->x, i) = pp_cv_s16((f32)NAT_AT(list->x, i) + shift[0]);
                NAT_AT(list->y, i) = pp_cv_s16((f32)NAT_AT(list->y, i) + shift[1]);
                NAT_AT(row->xs, i) = (f32)NAT_AT(list->x, i);
                NAT_AT(row->ys, i) = (f32)NAT_AT(list->y, i);
            }
            NAT_AT(scroll_done, nplayers - 1) = 1;
        }
    }
}

PPRet pp_thunk_screen_point_lists_scroll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    /* the harness state keeps the list pointers and the size record pointer as plain words of the image: make their targets objects */
    u32 addr;
    s32 slot;

    for (slot = 0; slot < 4; slot++) {
        addr = nat_peek_u32(0x80114628u + 4u * (u32)slot);
        if (addr) {
            point_lists[slot].list = (PointList *)nat_obj_at(NAT_SID_PointList, addr);
        }
    }
    addr = nat_peek_u32(0x80114638u);
    if (addr) {
        point_scroll_dims.dims = (ScreenDims *)nat_obj_at(NAT_SID_ScreenDims, addr);
    }
    pp_screen_point_lists_scroll();
    return r;
}
const PPPortInfo pp_info_screen_point_lists_scroll = { "screen_point_lists_scroll", 0x800FC9F8u, "", 'v', 32, pp_thunk_screen_point_lists_scroll, 'g' };
