/*
 * snd_node_requeue_state3 — moves a node to the front of the waiting list in state 3.
 *
 * Sets the node's state (+16) to 3, unlinks it from the list recorded at +8,
 * inserts it before the head of the waiting list and records that list at +8.
 * Nothing here concerns pitch.
 *
 * ROM: 0x800959DC (72 bytes)
 * Native: the node is a sound node (heap_800992AC_5440) and the list it is on is the SndNodeList its owner word points to (the playing list, the
 * waiting list or the free list); the unlink and the insert are the game's list routines (list_remove, list_insert_before).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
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
