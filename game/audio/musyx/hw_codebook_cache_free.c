/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free hook.
 *
 * ROM: 0x800121BC (68 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h); the words that hold block addresses go through mx_free_word.
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

extern u32 hw_codebook_nodes_block;          /* hw_codebook_cache_init.c */

void pp_hw_codebook_cache_free(void);

void pp_hw_codebook_cache_free(void)
{
    mx_free_word(codebook_buffers);
    mx_free_word(hw_codebook_nodes_block);
    free(codebook_nodes);
    codebook_nodes = NULL;
}
