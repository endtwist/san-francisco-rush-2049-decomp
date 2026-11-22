/*
 * snd_listeners_free — releases the 3D-sound listener of every player.
 *
 * For each of the num_humans (s16 0x8014A108) player records (76 bytes from
 * 0x8014A118) it returns the listener node stored at +68 to the free list and
 * sets +68 to -1. The helper object_activate (ROM 0x800D52D4) does the
 * release under the command lock 0x80142728.
 *
 * ROM: 0x800D5374 (328 bytes)
 * Native: the player records are players[] (the loop bound is checked against its length) and the listener nodes are heap_800C84FC_320
 * objects. The model keeps a player's node handle (s32) and the list heads as address words, so a handle is turned into its object with
 * nat_obj_at; the two list routines (still registry calls, they take the list header and the node as N64 addresses) are given the
 * addresses of the header members and of the node from the address map.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_node_hook_noop(u32 node);

void pp_snd_listeners_free(void);

typedef heap_800C84FC_320 ListenerNode;

/* Returns a listener node to the free list, unlinking it from the active list first if it is live (object_activate, ROM 0x800D52D4);
 * the handle -1 is no listener. */
static void listener_release(s32 handle)
{
    ListenerNode *node;
    if (handle == -1)
        return;
    node = (ListenerNode *)nat_obj_at(NAT_SID_heap_800C84FC_320, (u32)handle);
    nat_lock_take(NAT_LOCK_SOUND);
    pp_node_hook_noop(nat_map_n64(node));
    if (node->ready != 0) {
        list_remove(nat_map_n64(&snd_listener_list), nat_map_n64(node));
        node->ready = 0;
    }
    list_insert_before(nat_map_n64(&snd_listener_free_list), nat_map_n64(node), snd_listener_free_list.head);
    node->type = 1;
    nat_lock_give(NAT_LOCK_SOUND);
}

void pp_snd_listeners_free(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        listener_release(NAT_AT(players, i).handle_44);
        players[i].handle_44 = -1;
    }
}

PPRet pp_thunk_snd_listeners_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_free();
    return r;
}
const PPPortInfo pp_info_snd_listeners_free = { "snd_listeners_free", 0x800D5374u, "", 'v', 32, pp_thunk_snd_listeners_free, 'g' };
