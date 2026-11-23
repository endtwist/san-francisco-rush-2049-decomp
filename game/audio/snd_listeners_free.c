/*
 * snd_listeners_free — releases the 3D-sound listener of every player.
 *
 * For each of the num_humans player records it returns the listener node the
 * player holds (handle_44) to the free list and sets the handle to -1. The
 * helper object_activate does the release under the sound
 * command lock.
 *
 * ROM: 0x800D5374 (328 bytes)
 * Native: the player records are players[] (the loop bound is checked against its length) and the listener nodes are heap_800C84FC_320
 * objects. A player's node handle is a pointer to its node (the none value of nat_none.h for no listener); the two list headers are typed (their head and tail are listener nodes) and the list routines are called directly on them.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_none.h"
#include "native/nat_list.h"
void pp_node_hook_noop(const void *node);

void pp_snd_listeners_free(void);

typedef heap_800C84FC_320 ListenerNode;

NAT_LIST_CHECK(snd_listener_list_t, head, tail);
NAT_LIST_CHECK(snd_listener_free_list_t, head, tail);

/* Returns a listener node to the free list, unlinking it from the active list first if it is live (object_activate);
 * the handle -1 is no listener. */
static void listener_release(ListenerNode *handle)
{
    ListenerNode *node;
    if (nat_is_none_ptr(handle))
        return;
    node = (ListenerNode *)nat_resolve_obj(handle, NAT_SID_heap_800C84FC_320);
    nat_lock_take(NAT_LOCK_SOUND);
    pp_node_hook_noop(node);
    if (node->ready != 0) {
        pp_list_remove((NatList *)&snd_listener_list, node);
        node->ready = 0;
    }
    pp_list_insert_before((NatList *)&snd_listener_free_list, node, snd_listener_free_list.head);
    node->type = 1;
    nat_lock_give(NAT_LOCK_SOUND);
}

void pp_snd_listeners_free(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        listener_release(NAT_AT(players, i).handle_44);
        players[i].handle_44 = (ListenerNode *)nat_none_ptr();
    }
}

PPRet pp_thunk_snd_listeners_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_free();
    return r;
}
const PPPortInfo pp_info_snd_listeners_free = { "snd_listeners_free", 0x800D5374u, "", 'v', 32, pp_thunk_snd_listeners_free, 'g' };
