/*
 * effect_node_alloc — takes an effect node from the free list.
 *
 * Returns 0 when the free list (0x801392C8) is empty. Otherwise it pops the
 * node, raises the live count 0x8012E66C and the high-water mark 0x8012E678,
 * clears the node's link, fields +4, +8, +12, +16, +20 and sets its handle
 * (+6) to -1. The node is not linked into the active list; the caller does that.
 *
 * ROM: 0x80090284 (132 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_effect_node_alloc(void);

/* effect_node_alloc @ 0x80090284 */
u32 pp_effect_node_alloc(void)
{
    {
        u32 node;
        if (!LD(effect_nodes.free_list))
            return 0;
        node = LD(effect_nodes.free_list);
        ST(effect_nodes.free_list, pp_ld_u32(node + 0 /*Node.next*/));
        pp_st_s16(0x8012E66Cu, (s16)(pp_ld_s16(0x8012E66Cu) + 1));
        if (pp_ld_s16(0x8012E66Cu) > pp_ld_s16(0x8012E678u))
            pp_st_s16(0x8012E678u, pp_ld_s16(0x8012E66Cu));
        pp_st_u32(node + 0 /*Node.next*/, 0);
        pp_st_s16(node + 4 /*Node.field4*/, 0);
        pp_st_s16(node + 6 /*Node.field6*/, -1);
        pp_st_s16(node + 8 /*Node.field8*/, 0);
        pp_st_u32(node + 12 /*Node.fieldC*/, 0);
        pp_st_u32(node + 20 /*Node.field14*/, 0);
        pp_st_f32(node + 16 /*Node.field10*/, 0.0f);
        return node;
    }
}

PPRet pp_thunk_effect_node_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_effect_node_alloc();
    return r;
}
const PPPortInfo pp_info_effect_node_alloc = { "effect_node_alloc", 0x80090284u, "", 'i', 32, pp_thunk_effect_node_alloc, 'g' };
