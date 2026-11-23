/*
 * snd_listener_add — adds a 3D-sound listener and returns its node.
 *
 * Returns NULL (the handle -1) if the listener buffer (snd_buffers.listener) is not allocated. Otherwise, under the sound lock, it takes the
 * first node of the free list snd_listener_free_list, sets its type to 0, copies the four 3-float vectors a, b, c, d into the node, links it before
 * the head of the listener list snd_listener_list, sets its ready flag and returns the node.
 *
 * ROM: 0x800D63EC (324 bytes)
 * Native: the node is a heap_800C84FC_320 object (the list heads and tails are typed pointers) and the function returns it. The two list operations are the unlink of the free list and the insert before the head of the listener list,
 * both lists doubly linked and direct (indirect 0, doubly 1: what snd_listener_voice_pools_init sets), written on the nodes' typed next and prev
 * members and the head and tail words. An empty free list (the original stored through address 0) takes no node: the lock is released and the
 * result is NULL.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"

typedef heap_800C84FC_320 ListenerNode;

ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3]);

/* list_remove on the free list: unlinks `node` and counts it out */
static void free_list_unlink(ListenerNode *node)
{
    if (!snd_listener_free_list.doubly || snd_listener_free_list.indirect)
        pp_fault("listener free list is not a direct doubly linked list", snd_listener_free_list.doubly);
    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        snd_listener_free_list.tail = node->prev;
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        snd_listener_free_list.head = node->next;
    snd_listener_free_list.count = snd_listener_free_list.count - 1;
}

/* list_insert_before the head of the listener list (at the tail when the list is empty) and count it in */
static void listener_list_push_front(ListenerNode *node)
{
    ListenerNode *before = snd_listener_list.head;

    if (!snd_listener_list.doubly || snd_listener_list.indirect)
        pp_fault("listener list is not a direct doubly linked list", snd_listener_list.doubly);
    if (before != NULL) {
        if (before->prev != NULL)
            before->prev->next = node;
        else
            snd_listener_list.head = node;
        node->prev = before->prev;
        before->prev = node;
    } else {
        ListenerNode *tail = snd_listener_list.tail;

        node->prev = tail;
        if (tail != NULL)
            tail->next = node;
        else
            snd_listener_list.head = node;
        snd_listener_list.tail = node;
    }
    node->next = before;
    snd_listener_list.count = snd_listener_list.count + 1;
}

ListenerNode *pp_snd_listener_add(const f32 a[3], const f32 b[3], const f32 c[3], const f32 d[3])
{
    ListenerNode *node;
    if (snd_buffers.listener == 0)
        return NULL;
    nat_lock_take(NAT_LOCK_SOUND);
    if (snd_listener_free_list.head == NULL) {
        nat_lock_give(NAT_LOCK_SOUND);
        return NULL;
    }
    node = snd_listener_free_list.head;
    free_list_unlink(node);
    node->type = 0;
    node->a_x = a[0];
    node->a_y = a[1];
    node->a_z = a[2];
    node->b_x = b[0];
    node->b_y = b[1];
    node->b_z = b[2];
    node->c_x = c[0];
    node->c_y = c[1];
    node->c_z = c[2];
    node->d_x = d[0];
    node->d_y = d[1];
    node->d_z = d[2];
    listener_list_push_front(node);
    node->ready = 1;
    nat_lock_give(NAT_LOCK_SOUND);
    return node;
}
