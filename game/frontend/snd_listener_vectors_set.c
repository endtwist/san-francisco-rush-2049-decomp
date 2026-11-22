/*
 * snd_listener_vectors_set — copies four vectors into a node.
 *
 * Unless node is -1: takes the lock queue 0x80142728, runs node_hook_noop on the node, copies the three floats of a, b, c and d into node +12, +24, +36 and +48, and releases the lock.
 *
 * ROM: 0x800DEBAC (224 bytes)
 * Native: the node has no record type yet, so the function takes the four vectors it writes (node + 12, 4 x 3 floats) as one typed array; NULL stands for the
 * node handle -1. The sources are typed vector pointers. The lock queue (0x80142728) is an OS object outside the native state and stays a ROM address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include <assert.h>

void pp_node_hook_noop(u32 node);   /* extern: override in game/frontend/ */
void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d);

void pp_snd_listener_vectors_set(f32 (*node_vectors)[3], const f32 *a, const f32 *b, const f32 *c, const f32 *d)
{
    const f32 *source[4];
    int v, k;
    source[0] = a;
    source[1] = b;
    source[2] = c;
    source[3] = d;
    if (node_vectors != NULL) {
        rom_osRecvMesg(nat_map_n64(&unk_80142728), 0, 1);      /* the listener lock: a queue object of the kernel */
        pp_node_hook_noop(nat_map_n64(node_vectors) - 12);
        for (v = 0; v < 4; v++)
            for (k = 0; k < 3; k++)
                node_vectors[v][k] = source[v][k];
        rom_osSendMesg(nat_map_n64(&unk_80142728), 0, 0);
    }
}

PPRet pp_thunk_snd_listener_vectors_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 (*node_vectors)[3] = a[0].v.i == 0xFFFFFFFFu ? NULL : (f32 (*)[3])nat_ptr(a[0].v.i + 12);
    assert(node_vectors == NULL || !nat_is_token(node_vectors));   /* the node's vectors must be state the model has */
    pp_snd_listener_vectors_set(node_vectors, (const f32 *)nat_ptr(a[1].v.i), (const f32 *)nat_ptr(a[2].v.i),
                                (const f32 *)nat_ptr(a[3].v.i), (const f32 *)nat_ptr(a[4].v.i));
    return r;
}
const PPPortInfo pp_info_snd_listener_vectors_set = { "snd_listener_vectors_set", 0x800DEBACu, "iiiii", 'v', 32, pp_thunk_snd_listener_vectors_set, 'g' };
