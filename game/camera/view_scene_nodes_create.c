/*
 * view_scene_nodes_create — creates one scene node per view.
 *
 * When the byte 0x8013F1D8 is positive, or the track selector 0x8014978C is
 * between 7 and 11, it only runs player_xform_table_clear. Otherwise, for each
 * view (count in the s16 0x80151AD0) it allocates a transform (xform_alloc),
 * stores it in the table at 0x80124FD0 and creates a scene node from the name
 * string at 0x8012120C (res_record_find_by_name) with the view's bit in the mask.
 *
 * ROM: 0x800BB69C (344 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c (typed interface of the hub contract) */
Xform *pp_xform_alloc(void);                                           /* render/xform_alloc.c */
void player_xform_table_clear(void);                                   /* physics/player_xform_table_clear.c */

void pp_view_scene_nodes_create(void);

/* view_scene_nodes_create @ 0x800BB69C */
void pp_view_scene_nodes_create(void)
{
    s32 i;
    s32 handle;
    Xform *xform;

    if (fog_level > 0) {
        player_xform_table_clear();
        return;
    }
    if (track_index == 7 || track_index == 8 || track_index == 9 || track_index == 10 || track_index == 11 || track_index == 12 ||
        track_index == 13 || track_index == 17 || track_index == 18) {
        player_xform_table_clear();
        return;
    }
    /* the player xform table: four words at 0x80124FD0 (player_xform) */
    for (i = 0; i < nplayers; i++) {

        handle = pp_res_record_find_by_name((const u8 *)(&res_name_strings[0x14]), 0, (s8)(lang.language - 1), 1);
        xform = pp_xform_alloc();
        NAT_AT(player_xform, i).xform = xform;
        scene_node_create(handle, xform, -1, ((s16)(1 << (i & 31)) << 8) ^ 3840);
    }
}

PPRet pp_thunk_view_scene_nodes_create(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_scene_nodes_create();
    return r;
}
const PPPortInfo pp_info_view_scene_nodes_create = { "view_scene_nodes_create", 0x800BB69Cu, "", 'v', 32, pp_thunk_view_scene_nodes_create, 'g' };
