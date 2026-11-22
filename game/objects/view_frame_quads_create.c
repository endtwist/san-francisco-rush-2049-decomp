/*
 * view_frame_quads_create — creates the four per-view quads and their blit list.
 *
 * For each of four views it looks up a texture, builds a quad from the
 * rectangle in the table at 0x80114264 (selected by player count, 56 bytes per
 * view, scaled by 1025) and allocates a primitive list into 0x80114628[i]. When
 * 0x8011463C[players - 1] is 1 the points are rewritten as shorts. It ends by
 * creating a multi-blit from one of two lists (HUD flag 128 chooses).
 *
 * ROM: 0x800B8374 (732 bytes)
 * Native: the rectangle rows are scroll_points[(players - 1) * 4 + view] (spec), the primitive lists point_lists[view].list (PointList, made at the
 * address prim_alloc returns), the texture record point_scroll_dims.dims and the flag table frame_quad_flags ((players - 1) * 4 + view) / scroll_done. MBOX_FindTexture_Err is called
 * directly (the texture id is a local). prim_alloc is still a registry call on addresses (its record is textured: the thunk gives it the texture records):
 * the twelve quad coordinates and the four parameter bytes copied from 0x8011464C go through the frame slots of the unconverted port (56-byte frame:
 * coordinates at offset 0, parameter at 52; audio/nat_frame.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"

#define QUAD_TEXTURE_NAME 0x801202E8u /* ROM string: the texture of the frame quads */
#define QUAD_LIST_FLAG_128 0x8011421Cu /* ROM blit lists: the multi-blit of the frame quads (HUD flag 128 chooses) */
#define QUAD_LIST_DEFAULT 0x801141D4u

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* hud/MBOX_FindTexture_Err.c */

void pp_view_frame_quads_create(void);

void pp_view_frame_quads_create(void)
{
    s32 i;
    s32 k;
    f32 scale;
    f32 left;
    f32 top;
    f32 right;
    f32 bottom;
    u32 coord;
    s16 texid;
    u32 param;
    PointList *list;
    const ScrollPoint *row;

    unk_801391E4 = 1025;
    coord = nat_map_n64(NAT_FRAME_SLOT(56, 0));
    param = nat_map_n64(NAT_FRAME_SLOT(56, 52));
    for (i = 0; i < 4; i++) {
        nat_st_u32(param, frame_quad_param);
        point_scroll_dims.dims = (ScreenDims *)pp_MBOX_FindTexture_Err((const char *)nat_ptr(QUAD_TEXTURE_NAME), &texid, 0, (s8)(lang.unk_0_0 - 1), 1);
        scale = (f32)unk_801391E4;
        row = &NAT_AT(scroll_points, (nplayers - 1) * 4 + i);
        right = row->rect[1] * scale;
        bottom = row->rect[3] * scale;
        left = row->rect[0] * scale;
        top = row->rect[2] * scale;
        nat_st_f32(coord + 0, right);
        nat_st_f32(coord + 4, bottom);
        nat_st_f32(coord + 8, scale);
        nat_st_f32(coord + 12, left);
        nat_st_f32(coord + 16, bottom);
        nat_st_f32(coord + 20, scale);
        nat_st_f32(coord + 24, left);
        nat_st_f32(coord + 28, top);
        nat_st_f32(coord + 32, scale);
        nat_st_f32(coord + 36, right);
        nat_st_f32(coord + 40, top);
        nat_st_f32(coord + 44, scale);
        list = (PointList *)nat_obj_at(NAT_SID_PointList,
                                       prim_alloc(4, coord, (u16)texid, param, NAT_AT(frame_quad_flags, (nplayers - 1) * 4 + i) | 4624, 1));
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
        unk_80114624 = NewMultiBlit(0, 0, QUAD_LIST_FLAG_128, 2);
    else
        unk_80114624 = NewMultiBlit(0, 0, QUAD_LIST_DEFAULT, 2);
}

PPRet pp_thunk_view_frame_quads_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_frame_quads_create();
    return r;
}
const PPPortInfo pp_info_view_frame_quads_create = { "view_frame_quads_create", 0x800B8374u, "", 'v', 32, pp_thunk_view_frame_quads_create, 'g' };
