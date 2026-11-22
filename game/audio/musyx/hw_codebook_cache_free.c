/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free callback (0x8003801C).
 *
 * ROM: 0x800121BC (68 bytes)
 * dc-direct: 0x8010FCC0=render/heap_free_locked_tail.c   (the service hook: musyx_hooks.h)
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
    mx_free(unk_8003833C);
    mx_free(hw_codebook_nodes_block);
    free(unk_80038338);
    unk_80038338 = NULL;
}

PPRet pp_thunk_hw_codebook_cache_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_codebook_cache_free();
    return r;
}
const PPPortInfo pp_info_hw_codebook_cache_free = { "hw_codebook_cache_free", 0x800121BCu, "", 'v', 32, pp_thunk_hw_codebook_cache_free, 'g' };
