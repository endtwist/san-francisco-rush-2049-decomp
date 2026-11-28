/*
 * view_scene_nodes_create — creates one scene node per view.
 *
 * When fog_level is positive, or track_index is between 7 and 11, it only runs player_xform_table_clear. Otherwise, for each view (nplayers) it
 * allocates a transform (xform_alloc), stores it in player_xform and creates a scene node from the name string res_name_strings[20]
 * (res_record_find_by_name) with the view's bit in the mask.
 *
 * ROM: 0x800BB69C (344 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s32 scene_node_create(s32 id, Xform *object, s16 parent, s32 flags);   /* render/scene_node_create.c (typed interface of the hub contract) */
Xform *pp_xform_alloc(void);                                           /* render/xform_alloc.c */
void player_xform_table_clear(void);                                   /* physics/player_xform_table_clear.c */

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
    /* the player xform table: four entries */
    for (i = 0; i < nplayers; i++) {

        handle = pp_res_record_find_by_name((const u8 *)(&res_name_strings[0x14]), 0, (s8)(lang.language - 1), 1);
        xform = pp_xform_alloc();
        ARRAY_AT(player_xform, i).xform = xform;
        scene_node_create(handle, xform, -1, ((s16)(1 << (i & 31)) << 8) ^ 3840);
    }
}
