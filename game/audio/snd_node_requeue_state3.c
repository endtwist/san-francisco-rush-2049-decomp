/*
 * snd_node_requeue_state3 — moves a node to the front of list 0x80144C50 in state 3.
 *
 * Sets the node's state (+16) to 3, unlinks it from the list recorded at +8
 * with list_remove, inserts it before the head of list 0x80144C50 with
 * list_insert_before and records that list at +8. Nothing here concerns pitch.
 *
 * ROM: 0x800959DC (72 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_snd_node_requeue_state3(rec59_t *n);

/* Moves node n from the list it is on to the waiting list: state 3, owner = the waiting list. The node is an element of the
 * sound node table (rec59); the list routines take the nodes and list headers by their N64 address. */
void pp_snd_node_requeue_state3(rec59_t *n)
{
    n->unk_10 = 3;
    list_remove((u32)n->unk_8, nat_map_n64(n));
    list_insert_before(nat_map_n64(&snd_wait_list), nat_map_n64(n), list2);
    n->unk_8 = (s32)nat_map_n64(&snd_wait_list);
}

PPRet pp_thunk_snd_node_requeue_state3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_node_requeue_state3((rec59_t *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_snd_node_requeue_state3 = { "snd_node_requeue_state3", 0x800959DCu, "i", 'v', 32, pp_thunk_snd_node_requeue_state3, 'g' };
