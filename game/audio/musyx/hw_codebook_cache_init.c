/*
 * hw_codebook_cache_init — MusyX hardware layer: builds the ADPCM codebook
 * cache.
 *
 * Allocates `count` 20-byte nodes and `count` 256-byte buffers (the buffer
 * area is invalidated with osInvalDCache), links the nodes into a doubly
 * linked free list (head 0x80038348, each node pointing at its own buffer)
 * and empties the active list (0x80038344).
 *
 * ROM: 0x80011F60 (604 bytes)
 */
#include "pp_rt.h"

void pp_hw_codebook_cache_init(s32 count);

void pp_hw_codebook_cache_init(s32 count)
{
    {
        s32 i;
        pp_st_u32(0x80038338u, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai((u32)count * 20u), pp_ai(0)));
        pp_st_u32(0x8003833Cu, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai((u32)(count * 256)), pp_ai(0)));
        pp_call_v(0x800084E0u, "ii", "func_800084E0", 2, pp_ai(pp_ld_u32(0x8003833Cu)), pp_ai((u32)(count * 256)));
        pp_st_u32(0x80038344u, 0);
        pp_st_u32(0x80038348u, pp_ld_u32(0x80038338u));
        pp_st_u32(pp_ld_u32(0x80038338u) + 0 * 20u + 8 /*AudioBufferNode.buffer*/, pp_ld_u32(0x8003833Cu));
        pp_st_u32(pp_ld_u32(0x80038338u) + 0 * 20u + 4 /*AudioBufferNode.previous*/, 0);
        for (i = 1; i < count; i++)
            {
                pp_st_u32(pp_ld_u32(0x80038338u) + (u32)i * 20u + 4 /*AudioBufferNode.previous*/, pp_ld_u32(0x80038338u) + (u32)(i - 1) * 20u);
                pp_st_u32(pp_ld_u32(0x80038338u) + (u32)(i - 1) * 20u + 0 /*AudioBufferNode.next*/, pp_ld_u32(0x80038338u) + (u32)i * 20u);
                pp_st_u32(pp_ld_u32(0x80038338u) + (u32)i * 20u + 8 /*AudioBufferNode.buffer*/, pp_ld_u32(0x8003833Cu) + (u32)(i * 256) * 1u);
            }
        pp_st_u32(pp_ld_u32(0x80038338u) + (u32)(i - 1) * 20u + 0 /*AudioBufferNode.next*/, 0);
        pp_st_u32(0x80038340u, 0);
    }
}

PPRet pp_thunk_hw_codebook_cache_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_codebook_cache_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_codebook_cache_init = { "hw_codebook_cache_init", 0x80011F60u, "i", 'v', 32, pp_thunk_hw_codebook_cache_init, 'g' };
