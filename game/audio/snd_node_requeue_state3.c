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

void pp_snd_node_requeue_state3(u32 n);

void pp_snd_node_requeue_state3(u32 n)
{
    {
        pp_st_s32(n + 16 /*Node.state*/, 3);
        pp_call_v(0x8009211Cu, "ii", "list_remove", 2, pp_ai(pp_ld_u32(n + 8 /*Node.next*/)), pp_ai(n));
        pp_call_v(0x80091FBCu, "iii", "list_insert_before", 3, pp_ai(0x80144C50u), pp_ai(n), pp_ai(pp_ld_u32(0x80144C50u + 8 /*Node.next*/)));
        pp_st_u32(n + 8 /*Node.next*/, 0x80144C50u);
    }
}

PPRet pp_thunk_snd_node_requeue_state3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_node_requeue_state3(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_node_requeue_state3 = { "snd_node_requeue_state3", 0x800959DCu, "i", 'v', 32, pp_thunk_snd_node_requeue_state3, 'g' };
