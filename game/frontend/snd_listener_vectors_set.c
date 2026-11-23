/*
 * snd_listener_vectors_set — copies four vectors into a node.
 *
 * Unless node is -1: takes the sound command lock (0x80142728 in the ROM), runs node_hook_noop on the node, copies the three floats of a, b, c and d into node +12, +24, +36 and +48, and releases the lock.
 *
 * ROM: 0x800DEBAC (224 bytes)
 * Native: the node has no record type yet, so the function takes the four vectors it writes (node + 12, 4 x 3 floats) as one typed array; NULL stands for the
 * node handle -1. The sources are typed vector pointers. The lock is the host sound command lock of nat_host.c (nat_snd_lock_take / nat_snd_lock_give); the ROM's hook on the node
 * (node_hook_noop, 8 bytes: jr ra) has no effect and is not called.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include <assert.h>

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
        nat_snd_lock_take();
        for (v = 0; v < 4; v++)
            for (k = 0; k < 3; k++)
                node_vectors[v][k] = source[v][k];
        nat_snd_lock_give();
    }
}
