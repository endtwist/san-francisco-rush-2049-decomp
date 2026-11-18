/*
 * hw_codebook_cache_free — MusyX hardware layer: frees the codebook cache's
 * buffer area and node array through the free callback (0x8003801C).
 *
 * ROM: 0x800121BC (68 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_codebook_cache_free(void);

void pp_hw_codebook_cache_free(void)
{
    {
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(pp_ld_u32(0x8003833Cu)));
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(pp_ld_u32(0x80038338u)));
    }
}

PPRet pp_thunk_hw_codebook_cache_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_codebook_cache_free();
    return r;
}
const PPPortInfo pp_info_hw_codebook_cache_free = { "hw_codebook_cache_free", 0x800121BCu, "", 'v', 32, pp_thunk_hw_codebook_cache_free, 'g' };
