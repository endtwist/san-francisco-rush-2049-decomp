/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free hook.
 *
 * ROM: 0x800121BC (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the blocks are freed by their payload pointers. The node array's block
 * is node 0 (codebook_nodes). The original leaves both words as they are: codebook_nodes keeps naming the freed block's address (no record stands
 * there any more) until hw_codebook_cache_init sets it again (mx_free_records, musyx_hooks.h).
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"

void hw_codebook_cache_free(void)
{
    mx_free(codebook_buffers);
    codebook_nodes = (CodebookNode *)mx_free_records(codebook_nodes);
}
