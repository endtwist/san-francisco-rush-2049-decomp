/*
 * effect_node_free — returns an effect node to the free list.
 *
 * Hides the node's scene node (handle at +6, if non-negative), clears its
 * state (+20) and handle, and when unlink is non-zero removes it from the
 * active list headed at 0x801391F0. The node is then pushed on the free list
 * (0x801392C8), the live count 0x8012E66C drops by one and the high-water mark
 * 0x8012E678 is kept at least as large as the count.
 *
 * ROM: 0x8009079C (260 bytes)
 */
#include "pp_rt.h"

void pp_effect_node_free(u32 node, s32 unlink);

/* entity_transform_apply @ 0x8009079C */
void pp_effect_node_free(u32 node, s32 unlink)
{
    {
        u32 previous;
        u32 current;
        if (pp_ld_s16(node + 6 /*Node.handle*/) >= 0)
            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)(s32)pp_ld_s16(node + 6 /*Node.handle*/)), pp_ai(1), pp_ai(15));
        pp_st_s32(node + 20 /*Node.state*/, 0);
        pp_st_s16(node + 6 /*Node.handle*/, -1);
        if (unlink)
            {
                current = pp_ld_u32(0x801391F0u);
                if (node == current)
                    pp_st_u32(0x801391F0u, pp_ld_u32(current + 0 /*Node.next*/));
                else
                    {
                        previous = current;
                        while (current && (current = pp_ld_u32(current + 0 /*Node.next*/), node != current))
                            {
                                previous = current;
                            }
                        if (previous && pp_ld_u32(previous + 0 /*Node.next*/) == node)
                            pp_st_u32(previous + 0 /*Node.next*/, pp_ld_u32(node + 0 /*Node.next*/));
                    }
            }
        pp_st_u32(node + 0 /*Node.next*/, pp_ld_u32(0x801392C8u));
        pp_st_s16(0x8012E66Cu, (s16)(pp_ld_s16(0x8012E66Cu) - 1));
        pp_st_u32(0x801392C8u, node);
        if (pp_ld_s16(0x8012E678u) < pp_ld_s16(0x8012E66Cu))
            pp_st_s16(0x8012E678u, pp_ld_s16(0x8012E66Cu));
    }
}

PPRet pp_thunk_effect_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_effect_node_free(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_effect_node_free = { "effect_node_free", 0x8009079Cu, "ii", 'v', 32, pp_thunk_effect_node_free, 'g' };
