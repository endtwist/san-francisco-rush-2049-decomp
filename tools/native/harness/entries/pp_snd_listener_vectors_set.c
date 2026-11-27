/*
 * pp_snd_listener_vectors_set -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original's first argument is the listener node (-1: none) and it stored the vectors at node + 12, + 24, + 36 and + 48. The native function takes the pointer to
 * the node's first vector (the caller passes &node->a_x) and the four source vectors as float pointers: the entry makes the node object, passes the address of its
 * first vector and reads each source vector (a word of the caller's frame or of the state) into a local.
 */
#include "../tools/native/harness/nat_ser.h"
#include "native/types.h"
#include "../tools/native/harness/nat_thunk.h"
#include "audio/snd_listener.h"

void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d);

static PPRet dc_thunk_pp_snd_listener_vectors_set(const PPArg *a)
{
    PPRet r;
    f32 vec[4][3];
    ListenerNode *node = NULL;
    u32 v, k;

    memset(&r, 0, sizeof r);
    memset(vec, 0, sizeof vec);
    if (a[0].v.i != 0xFFFFFFFFu) {
        node = (ListenerNode *)nat_obj_at(NAT_SID_ListenerNode, a[0].v.i);
        for (v = 0; v < 4; v++)
            for (k = 0; k < 3; k++) {
                u32 bits = nt_rd32(a[1 + v].v.i + 4u * k);

                memcpy(&vec[v][k], &bits, 4);
            }
    }
    pp_snd_listener_vectors_set(node != NULL ? (f32 (*)[3])&node->a_x : NULL, vec[0], vec[1], vec[2], vec[3]);
    return r;
}
const PPPortInfo dc_info_pp_snd_listener_vectors_set = { "snd_listener_vectors_set", 0x800DEBACu, "iiiii", 'v', 32, dc_thunk_pp_snd_listener_vectors_set, 'g' };
