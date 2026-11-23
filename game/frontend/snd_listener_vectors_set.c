/*
 * snd_listener_vectors_set — copies four vectors into a listener node.
 *
 * Unless the node is NULL: takes the sound command lock, copies the three floats of each of a, b, c and d into the node's four vectors and releases
 * the lock. The ROM also ran a hook on the node (node_hook_noop, which does nothing); it is not called.
 *
 * ROM: 0x800DEBAC (224 bytes)
 */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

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
