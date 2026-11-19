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
#include "native/types.h"
#include "native/nat.h"

heap_8010FC80_6144 *pp_hw_sample_cache_take_line(u32 tag);

/* Appends a node at the most recently used end of the line list (head_038358) */
static void line_append_recent(heap_8010FC80_6144 *node)
{
    if (head_038358 == NULL) {
        node->next_node = tail;
        if (node->next_node != NULL)
            tail->prev_node = node;
        tail = node;
        head_038358 = node;
    } else {
        node->next_node = NULL;
        node->prev_node = head_038358;
        head_038358->next_node = node;
        head_038358 = node;
    }
}

/* Takes a line: the first node of the free list, or, with the free list empty, the least recently used line (the tail). Either way the node
 * ends up at the recent end of the list. `tag` is not used. */
heap_8010FC80_6144 *pp_hw_sample_cache_take_line(u32 tag)
{
    (void)tag;
    heap_8010FC80_6144 *node;
    if (unk_8003835C != NULL) {
        node = unk_8003835C;
        unk_8003835C = node->next_node;
        if (unk_8003835C != NULL)
            unk_8003835C->prev_node = NULL;
        line_append_recent(node);
        return node;
    }
    node = tail;
    node->next_node->prev_node = NULL;
    tail = node->next_node;
    head_038358->next_node = node;
    node->prev_node = head_038358;
    node->next_node = NULL;
    head_038358 = node;
    return node;
}

PPRet pp_thunk_hw_sample_cache_take_line(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_map_n64(pp_hw_sample_cache_take_line(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_take_line = { "hw_sample_cache_take_line", 0x80012660u, "i", 'i', 32, pp_thunk_hw_sample_cache_take_line, 'g' };
