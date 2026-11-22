/*
 * hw_codebook_cache_age — MusyX hardware layer: ages the ADPCM codebook
 * cache.
 *
 * Decrements the non-zero countdown of every node on the active list (head
 * 0x80038344). A node whose countdown is 0 may be recycled by
 * pp_hw_codebook_fetch().
 *
 * ROM: 0x80012200 (52 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
u32 pp_hw_codebook_fetch(u32 id);

void pp_hw_codebook_cache_age(void);

void pp_hw_codebook_cache_age(void)
{
    heap_8010FC80_1920 *node;
    for (node = (heap_8010FC80_1920 *)active; node != NULL; node = node->next) {
        if (node->countdown != 0) {
            node->countdown = (u16)(node->countdown - 1);
        }
    }
}
