/*
 * snd_listeners_free — releases the 3D-sound listener of every player.
 *
 * For each of the num_humans player records it returns the listener node the player holds to the free list and sets the handle to "none". The
 * release (object_activate) is done under the sound command lock.
 *
 * ROM: 0x800D5374 (328 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/mutexes.h"
#include "native/layout.h"
#include "native/array_bounds.h"
#include "native/none.h"
#include "native/list.h"
#include "snd_listener.h"
void pp_node_hook_noop(const void *node);

HOST_LIST_CHECK(snd_listener_list_t, head, tail);
HOST_LIST_CHECK(snd_listener_free_list_t, head, tail);

/* Returns a listener node to the free list, unlinking it from the active list first if it is live (object_activate);
 * the handle "no listener" releases nothing. */
static void listener_release(ListenerNode *handle)
{
    ListenerNode *node;
    if (snd_listener_is_none(handle))
        return;
    node = handle;
    mutex_take(MUTEX_SOUND);
    pp_node_hook_noop(node);
    if (node->ready != 0) {
        pp_list_remove((HostList *)&snd_listener_list, node);
        node->ready = 0;
    }
    pp_list_insert_before((HostList *)&snd_listener_free_list, node, snd_listener_free_list.head);
    node->type = 1;
    mutex_give(MUTEX_SOUND);
}

void snd_listeners_free(void)
{
    s32 i;
    for (i = 0; i < num_humans; i++) {
        listener_release(ARRAY_AT(players, i).listener);
        ARRAY_AT(players, i).listener = snd_listener_none();
    }
}
