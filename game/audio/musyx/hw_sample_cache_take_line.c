/*
 * hw_sample_cache_take_line — MusyX hardware layer: gets a sample cache
 * line.
 *
 * Takes a node from the free list (0x8003835C) or, when it is empty,
 * recycles the least recently used one (list end at 0x80038354), and appends
 * it at the most recently used end (0x80038358). Returns the node; `tag` is
 * not used here.
 *
 * ROM: 0x80012660 (208 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

u32 pp_hw_sample_cache_take_line(u32 tag);

u32 pp_hw_sample_cache_take_line(u32 tag)
{
    {
        u32 node;
        if (pp_ld_u32(0x8003835Cu) != 0)
            {
                node = pp_ld_u32(0x8003835Cu);
                pp_st_u32(0x8003835Cu, LDR(heap_8010FC80_6144, node, next_node));
                if (pp_ld_u32(0x8003835Cu) != 0)
                    {
                        pp_st_u32(pp_ld_u32(0x8003835Cu) + 4 /*AudioCacheNode.previous*/, 0);
                    }
                if (LD(head_038358) == 0)
                    {
                        STR(heap_8010FC80_6144, node, next_node, LD(g_tail));
                        if (LDR(heap_8010FC80_6144, node, next_node) != 0)
                            {
                                pp_st_u32(LD(g_tail) + 4 /*AudioCacheNode.previous*/, node);
                            }
                        ST(g_tail, node);
                        ST(head_038358, node);
                    }
                else
                    {
                        STR(heap_8010FC80_6144, node, next_node, 0);
                        STR(heap_8010FC80_6144, node, prev_node, LD(head_038358));
                        pp_st_u32(LD(head_038358) + 0 /*AudioCacheNode.next*/, node);
                        ST(head_038358, node);
                    }
                return node;
            }
        node = LD(g_tail);
        pp_st_u32(LDR(heap_8010FC80_6144, node, next_node) + 4 /*AudioCacheNode.previous*/, 0);
        ST(g_tail, LDR(heap_8010FC80_6144, node, next_node));
        pp_st_u32(LD(head_038358) + 0 /*AudioCacheNode.next*/, node);
        STR(heap_8010FC80_6144, node, prev_node, LD(head_038358));
        STR(heap_8010FC80_6144, node, next_node, 0);
        ST(head_038358, node);
        return node;
    }
}

PPRet pp_thunk_hw_sample_cache_take_line(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_hw_sample_cache_take_line(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_take_line = { "hw_sample_cache_take_line", 0x80012660u, "i", 'i', 32, pp_thunk_hw_sample_cache_take_line, 'g' };
