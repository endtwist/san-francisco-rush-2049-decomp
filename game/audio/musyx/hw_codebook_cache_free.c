/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free hook.
 *
 * ROM: 0x800121BC (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the words that hold block addresses go through mx_free_word. The node array's block
 * is node 0 (codebook_nodes). The original leaves both words as they are: codebook_nodes keeps naming the freed block's address (no record stands
 * there any more) until hw_codebook_cache_init sets it again (mx_free_records, which hw_sample_cache_free uses too).
 */
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"

/* frees the heap block of a record array (`records`, its record 0) and returns what the original's pointer word holds afterwards: the address of the
 * freed block */
void *mx_free_records(void *records)
{
    u32 address = MX_ADDR(records);

    mx_free(records);
    return nat_map_host(address);
}

void pp_hw_codebook_cache_free(void)
{
    mx_free_word(codebook_buffers);
    codebook_nodes = (CodebookNode *)mx_free_records(codebook_nodes);
}
