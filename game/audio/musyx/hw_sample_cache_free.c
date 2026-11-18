/*
 * hw_sample_cache_free — MusyX hardware layer: frees the sample cache's node
 * array and line buffers through the free callback (0x8003801C).
 *
 * ROM: 0x8001261C (68 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_sample_cache_free(void);

void pp_hw_sample_cache_free(void)
{
    {
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(pp_ld_u32(0x80038350u)));
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(pp_ld_u32(0x8003834Cu)));
    }
}

PPRet pp_thunk_hw_sample_cache_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_sample_cache_free();
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_free = { "hw_sample_cache_free", 0x8001261Cu, "", 'v', 32, pp_thunk_hw_sample_cache_free, 'g' };
