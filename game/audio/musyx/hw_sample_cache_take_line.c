/*
 * hw_sample_cache_take_line — MusyX hardware layer: gets a sample cache
 * line.
 *
 * Takes a node from the free list (sample_cache_free) or, when it is empty,
 * recycles the least recently used one (list end at sample_cache_oldest), and appends
 * it at the most recently used end (sample_cache_newest). Returns the node; `tag` is
 * not used here.
 *
 * ROM: 0x80012660 (208 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

typedef heap_8010FC80_6144 CacheLine;   /* a line of the sample cache (hw_sample_cache_resolve.c) */

CacheLine *pp_hw_sample_cache_take_line(u32 tag);

/* Appends a node at the most recently used end of the line list (sample_cache_newest) */
static void line_append_recent(CacheLine *node)
{
    if (sample_cache_newest == NULL) {
        node->next_node = sample_cache_oldest;
        if (node->next_node != NULL)
            sample_cache_oldest->prev_node = node;
        sample_cache_oldest = node;
        sample_cache_newest = node;
    } else {
        node->next_node = NULL;
        node->prev_node = sample_cache_newest;
        sample_cache_newest->next_node = node;
        sample_cache_newest = node;
    }
}

/* Takes a line: the first node of the free list, or, with the free list empty, the least recently used line (the tail). Either way the node
 * ends up at the recent end of the list. `tag` is not used. */
CacheLine *pp_hw_sample_cache_take_line(u32 tag)
{
    (void)tag;
    CacheLine *node;
    if (sample_cache_free != NULL) {
        node = sample_cache_free;
        sample_cache_free = node->next_node;
        if (sample_cache_free != NULL)
            sample_cache_free->prev_node = NULL;
        line_append_recent(node);
        return node;
    }
    node = sample_cache_oldest;
    node->next_node->prev_node = NULL;
    sample_cache_oldest = node->next_node;
    sample_cache_newest->next_node = node;
    node->prev_node = sample_cache_newest;
    node->next_node = NULL;
    sample_cache_newest = node;
    return node;
}
