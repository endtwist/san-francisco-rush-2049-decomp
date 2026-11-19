/*
 * view_record_pos_to_player_node — copies a view's x and z position to its linked object.
 *
 * If the node pointer of player `player` is non-null, the x and z floats of the player's view
 * (views[player].pos_24[0] and [2]) are copied into that node at +0x24 and +0x2C.
 *
 * ROM: 0x800B80C8 (84 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void view_record_pos_to_player_node(s32 player);

/* The table of per-player node pointers is player_xform (4 slots, each pointing at a 48-byte record of the pool arr_8015F740; the observed
 * node is element 1). */
static arr_8015F740_t *player_node(s32 player)
{
    return player_xform[nat_idx(player, 4)].xform;
}

void view_record_pos_to_player_node(s32 player)
{
    arr_8015F740_t *node = player_node(nat_idx(player, 4));

    if (node != NULL) {
        node->unk_24 = views[player].pos_24[0];
        node->unk_2C = views[player].pos_24[2];
    }
}

PPRet pp_thunk_view_record_pos_to_player_node(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    view_record_pos_to_player_node((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view_record_pos_to_player_node = { "view_record_pos_to_player_node", 0x800B80C8u, "i", 'v', 32, pp_thunk_view_record_pos_to_player_node, 'g' };
