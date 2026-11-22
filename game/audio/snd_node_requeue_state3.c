/*
 * snd_node_requeue_state3 — moves a node to the front of list 0x80144C50 in state 3.
 *
 * Sets the node's state (+16) to 3, unlinks it from the list recorded at +8,
 * inserts it before the head of list 0x80144C50 and records that list at +8.
 * Nothing here concerns pitch.
 *
 * ROM: 0x800959DC (72 bytes)
 * Native: the node is a sound node (heap_800992AC_5440). The list it is on is the sound list whose address its owner word holds (the playing
 * list 0x80144020, the waiting list 0x80144C50 or the free list 0x80143FF8); all are direct and doubly linked, which the list helpers of
 * nat_sndnode.h check. A node whose owner word is none of the three lists faults.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_sndnode.h"

#define SND_PLAYING_LIST_ADDRESS 0x80144020u
#define SND_WAIT_LIST_ADDRESS 0x80144C50u
#define SND_FREE_LIST_ADDRESS 0x80143FF8u

void pp_snd_node_requeue_state3(SndNode *n);

/* Unlinks the node from the sound list its owner word names. */
static void owner_list_remove(SndNode *n)
{
    switch (n->owner_list) {
    case SND_PLAYING_LIST_ADDRESS:
        snd_list_remove(0, snd_playing_list.doubly, &snd_playing_list.count, &snd_playing_list.head, &snd_playing_list.tail, n);
        break;
    case SND_WAIT_LIST_ADDRESS:
        snd_list_remove(snd_wait_list.indirect, snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, n);
        break;
    case SND_FREE_LIST_ADDRESS:
        snd_list_remove(snd_free_list.indirect, snd_free_list.doubly, &snd_free_list.count, &snd_free_list.head, &snd_free_list.tail, n);
        break;
    default:
        pp_fault("snd_node_requeue_state3: node owner is no sound list", n->owner_list);
    }
}

/* Moves node n from the list it is on to the front of the waiting list: state 3, owner = the waiting list. */
void pp_snd_node_requeue_state3(SndNode *n)
{
    n->state_s32 = 3;
    owner_list_remove(n);
    snd_list_insert_before(snd_wait_list.indirect, snd_wait_list.doubly, &snd_wait_list.count, &list2, &snd_wait_list.tail, n, snd_node_at(list2));
    n->owner_list = nat_map_n64(&snd_wait_list);
}
