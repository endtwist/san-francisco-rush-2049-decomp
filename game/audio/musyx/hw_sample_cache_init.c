/*
 * hw_sample_cache_init — MusyX hardware layer: builds the sample streaming
 * cache.
 *
 * Allocates `count` lines of 0x600 bytes (invalidated with osInvalDCache)
 * and `count` 24-byte nodes, empties the used list (0x80038354 to
 * 0x80038358) and links all nodes into the free list at 0x8003835C, each
 * pointing at its line.
 *
 * ROM: 0x800123A8 (628 bytes)
 */
#include "pp_rt.h"

void pp_hw_sample_cache_init(u16 count);

void pp_hw_sample_cache_init(u16 count)
{
    {
        s32 i;
        pp_st_u32(0x8003834Cu, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai((u32)(count * 1536)), pp_ai(0)));
        pp_call_v(0x800084E0u, "ii", "func_800084E0", 2, pp_ai(pp_ld_u32(0x8003834Cu)), pp_ai((u32)(count * 1536)));
        pp_st_u32(0x80038350u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai(count * 24u), pp_ai(0)));
        pp_st_u32(0x80038354u, 0);
        pp_st_u32(0x80038358u, 0);
        pp_st_u32(0x8003835Cu, pp_ld_u32(0x80038350u));
        pp_st_u32(pp_ld_u32(0x80038350u) + 0 * 24u + 4 /*AudioCacheNode.previous*/, 0);
        pp_st_u32(pp_ld_u32(0x80038350u) + 0 * 24u + 20 /*AudioCacheNode.buffer*/, pp_ld_u32(0x8003834Cu));
        for (i = 1; i < count; i++)
            {
                pp_st_u32(pp_ld_u32(0x80038350u) + (u32)(i - 1) * 24u + 0 /*AudioCacheNode.next*/, pp_ld_u32(0x80038350u) + (u32)i * 24u);
                pp_st_u32(pp_ld_u32(0x80038350u) + (u32)i * 24u + 4 /*AudioCacheNode.previous*/, pp_ld_u32(0x80038350u) + (u32)(i - 1) * 24u);
                pp_st_u32(pp_ld_u32(0x80038350u) + (u32)i * 24u + 20 /*AudioCacheNode.buffer*/, pp_ld_u32(0x8003834Cu) + (u32)(i * 1536) * 1u);
            }
        pp_st_u32(pp_ld_u32(0x80038350u) + (u32)(i - 1) * 24u + 0 /*AudioCacheNode.next*/, 0);
    }
}

PPRet pp_thunk_hw_sample_cache_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_sample_cache_init((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_sample_cache_init = { "hw_sample_cache_init", 0x800123A8u, "i", 'v', 32, pp_thunk_hw_sample_cache_init, 'g' };
