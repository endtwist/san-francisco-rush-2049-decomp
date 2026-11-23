/*
 * snd_node_requeue_state3 — moves a node to the front of the waiting list in state 3.
 *
 * Sets the node's state to 3, unlinks it from its owner list (the playing, waiting or free list), inserts it before the head of the waiting
 * list and records the waiting list as its owner.
 *
 * ROM: 0x800959DC (72 bytes)
 */
#include "native/types.h"
#include "native/nat_sndnode.h"

void pp_snd_node_requeue_state3(SndNode *n);

/* Moves node n from the list it is on to the front of the waiting list: state 3, owner = the waiting list. */
void pp_snd_node_requeue_state3(SndNode *n)
{
    n->state_s32 = 3;
    pp_list_remove((NatList *)n->owner_list, n);
    pp_list_insert_before((NatList *)&snd_wait_list, n, snd_wait_list.head);
    n->owner_list = &snd_wait_list;
}
