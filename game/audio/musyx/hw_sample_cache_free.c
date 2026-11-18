/*
 * hw_sample_cache_free — MusyX hardware layer: frees the sample cache's node
 * array and line buffers through the free callback (0x8003801C).
 *
 * ROM: 0x8001261C (68 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_sample_cache_free(void);

void pp_hw_sample_cache_free(void)
{
    pp_call_v(hw.free_fn, "i", "indirect", 1, pp_ai(nat_map_n64(unk_80038350)));
    pp_call_v(hw.free_fn, "i", "indirect", 1, pp_ai(unk_8003834C));
}

PPRet pp_thunk_hw_sample_cache_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_sample_cache_free();
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_free = { "hw_sample_cache_free", 0x8001261Cu, "", 'v', 32, pp_thunk_hw_sample_cache_free, 'g' };
