/*
 * snd_listener_vectors_set — copies four vectors into a node.
 *
 * Unless node is -1: takes the lock queue 0x80142728, runs node_hook_noop on the node, copies the three floats of a, b, c and d into node +12, +24, +36 and +48, and releases the lock.
 *
 * ROM: 0x800DEBAC (224 bytes)
 */
#include "pp_rt.h"

void pp_node_hook_noop(u32 node);   /* extern: override in game/frontend/ */
void pp_snd_listener_vectors_set(u32 node, u32 a, u32 b, u32 c, u32 d);

void pp_snd_listener_vectors_set(u32 node, u32 a, u32 b, u32 c, u32 d)
{
    {
        if (node != (u32)-1)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                pp_node_hook_noop(node);
                pp_st_f32(node + 12 /*Node.a*/ + 0 * 4u, pp_ld_f32(a + 0 * 4u));
                pp_st_f32(node + 12 /*Node.a*/ + 1 * 4u, pp_ld_f32(a + 1 * 4u));
                pp_st_f32(node + 12 /*Node.a*/ + 2 * 4u, pp_ld_f32(a + 2 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 0 * 4u, pp_ld_f32(b + 0 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 1 * 4u, pp_ld_f32(b + 1 * 4u));
                pp_st_f32(node + 24 /*Node.b*/ + 2 * 4u, pp_ld_f32(b + 2 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 0 * 4u, pp_ld_f32(c + 0 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 1 * 4u, pp_ld_f32(c + 1 * 4u));
                pp_st_f32(node + 36 /*Node.c*/ + 2 * 4u, pp_ld_f32(c + 2 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 0 * 4u, pp_ld_f32(d + 0 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 1 * 4u, pp_ld_f32(d + 1 * 4u));
                pp_st_f32(node + 48 /*Node.d*/ + 2 * 4u, pp_ld_f32(d + 2 * 4u));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
            }
    }
}

PPRet pp_thunk_snd_listener_vectors_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listener_vectors_set(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_snd_listener_vectors_set = { "snd_listener_vectors_set", 0x800DEBACu, "iiiii", 'v', 32, pp_thunk_snd_listener_vectors_set, 'g' };
