/*
 * view_record_pos_to_player_node — copies a view's x and z position to its linked object.
 *
 * If the node pointer of player `player` is non-null, the x and z floats of the player's view
 * (views[player].eye[0] and [2]) are copied into that node's translation (x and z).
 *
 * ROM: 0x800B80C8 (84 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void view_record_pos_to_player_node(s32 player);

/* The table of per-player node pointers is player_xform (4 slots, each pointing at a 48-byte record of the pool xform_pool; the observed
 * node is element 1). */
static Xform *player_node(s32 player)
{
    return player_xform[array_idx(player, 4)].xform;
}

void view_record_pos_to_player_node(s32 player)
{
    Xform *node = player_node(array_idx(player, 4));

    if (node != NULL) {
        node->pos_x = views[player].eye[0];
        node->pos_z = views[player].eye[2];
    }
}
