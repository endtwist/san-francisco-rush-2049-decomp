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

/* The table of per-player node pointers (4 words at 0x80124FD0): the model holds the first in scene_extra and the next three in
 * unk_80124FD4 as plain words, so the pointer is made from the word at the state boundary. The nodes are the 48-byte records of
 * arr_8015F740 (the only record the model gives the node's x and z floats at +0x24 and +0x2C; the observed node is element 1). */
static arr_8015F740_t *player_node(s32 player)
{
    s32 w = (player == 0) ? scene_extra.unk_0 : unk_80124FD4.unk_0[nat_idx(player - 1, 3)];

    return w != 0 ? &arr_8015F740[nat_idx((s32)(((u32)w - 0x8015F740u) / 0x30u), 17)] : NULL;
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
