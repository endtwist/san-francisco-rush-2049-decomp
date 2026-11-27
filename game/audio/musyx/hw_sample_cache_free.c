/*
 * hw_sample_cache_free — MusyX hardware layer: frees the sample cache's node
 * array and line buffers through the free hook.
 *
 * ROM: 0x8001261C (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the words that hold block addresses go through mx_free_word. The node array's block
 * is node 0 (sample_cache_lines). The original leaves both words as they are: sample_cache_lines keeps naming the freed block's address (nat_map_host
 * of it, no record stands there any more) until hw_sample_cache_init sets it again.
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx.h"


void pp_hw_sample_cache_free(void)
{
    u32 nodes = nat_map_n64(sample_cache_lines);

    mx_free_word(nodes);
    sample_cache_lines = (SampleCacheLine *)nat_map_host(nodes);
    mx_free_word(sample_cache_buffers);
}
