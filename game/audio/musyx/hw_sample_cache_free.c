/*
 * hw_sample_cache_free — MusyX hardware layer: frees the sample cache's node
 * array and line buffers through the free hook.
 *
 * ROM: 0x8001261C (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the words that hold block addresses go through mx_free_word.
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

extern u32 hw_sample_nodes_block;            /* hw_sample_cache_init.c */

void pp_hw_sample_cache_free(void);

void pp_hw_sample_cache_free(void)
{
    mx_free_word(hw_sample_nodes_block);
    free(sample_cache_lines);
    sample_cache_lines = NULL;
    mx_free_word(sample_cache_buffers);
}
