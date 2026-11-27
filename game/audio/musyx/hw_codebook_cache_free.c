/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free hook.
 *
 * ROM: 0x800121BC (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the words that hold block addresses go through mx_free_word. The node array's block
 * is node 0 (codebook_nodes). The original leaves both words as they are: codebook_nodes keeps naming the freed block's address (nat_map_host of it,
 * no record stands there any more) until hw_codebook_cache_init sets it again.
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx.h"


void pp_hw_codebook_cache_free(void)
{
    u32 nodes = nat_map_n64(codebook_nodes);

    mx_free_word(codebook_buffers);
    mx_free_word(nodes);
    codebook_nodes = (CodebookNode *)nat_map_host(nodes);
}
