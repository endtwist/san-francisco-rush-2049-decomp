/*
 * heap_block_alloc — first-fit block allocator (the caller holds the heap lock).
 *
 * Rounds the size up to 32 and walks the heap's blocks from the first, stopping
 * at the first free block that is big enough. If at least 64 bytes would be
 * left over, the block is split and the remainder becomes a new free block
 * (magic 0xFEDCBA98, owner 0, tag 0). The chosen block is marked used with the
 * given owner and tag and its payload address (block + 32) is returned. There
 * is no out-of-memory path: it assumes the scan found a block.
 *
 * ROM: 0x80097384 (228 bytes)
 */
#include "pp_rt.h"

u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);

/* heap_block_alloc @ 0x80097384 */
u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag)
{
    {
        u32 b;
        u32 n;
        u32 total = 0;
        u32 largest = 0;
        u32 bs;
        size = (size + 31) & (u32)~31;
        for (b = pp_ld_u32(heap + 8 /*Heap.first*/); b != 0; b = pp_ld_u32(b + 4 /*Block.next*/))
            {
                if (pp_ld_s8(b + 20 /*Block.used*/) == 0)
                    {
                        bs = pp_ld_u32(b + 12 /*Block.size*/);
                        total = total + bs;
                        if (largest < bs)
                            {
                                largest = bs;
                            }
                        if (bs >= size)
                            {
                                break;
                            }
                    }
            }
        bs = pp_ld_u32(b + 12 /*Block.size*/);
        if (bs - size >= 64)
            {
                n = b + size * 1u + 32 * 1u;
                pp_st_u32(n + 4 /*Block.next*/, pp_ld_u32(b + 4 /*Block.next*/));
                if (pp_ld_u32(n + 4 /*Block.next*/) != 0)
                    {
                        pp_st_u32(pp_ld_u32(n + 4 /*Block.next*/) + 8 /*Block.prev*/, n);
                    }
                else
                    {
                        pp_st_u32(heap + 12 /*Heap.last*/, n);
                    }
                pp_st_u32(n + 8 /*Block.prev*/, b);
                pp_st_u32(n + 12 /*Block.size*/, pp_ld_u32(b + 12 /*Block.size*/) - size - 32);
                pp_st_u32(n + 16 /*Block.owner*/, 0);
                pp_st_s8(n + 20 /*Block.used*/, 0);
                pp_st_u8(n + 21 /*Block.tag*/, 0);
                pp_st_u8(n + 22 /*Block.pad16*/ + 0 * 1u, 0);
                pp_st_u32(n + 0 /*Block.magic*/, 4275878552u);
                pp_st_u32(b + 4 /*Block.next*/, n);
                pp_st_u32(b + 12 /*Block.size*/, size);
            }
        pp_st_s8(b + 20 /*Block.used*/, 1);
        pp_st_u32(b + 16 /*Block.owner*/, owner);
        pp_st_u8(b + 21 /*Block.tag*/, (u8)tag);
#ifdef PP_TRACE
        pp_trace_alloc(b + 32);
#endif
        return b + 32 * 1u;
    }
}

PPRet pp_thunk_heap_block_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_block_alloc(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_alloc = { "heap_block_alloc", 0x80097384u, "iiii", 'i', 32, pp_thunk_heap_block_alloc, 'g' };
