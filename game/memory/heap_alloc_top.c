/*
 * heap_alloc_top — allocates from the top (high-address end) of a heap.
 *
 * Like heap_alloc but scans backwards from the last block for the first free
 * block that is large enough, and takes the high end of it: the new used block
 * (owner 0, tag 0) is carved from the tail, leaving the rest free, unless less
 * than 64 bytes would remain, in which case the whole block is used. The size
 * is rounded up to 32 and the heap lock (0x80152770) is held. A heap argument
 * of 0 selects the default heap at 0x801527C8. Returns the payload address.
 *
 * ROM: 0x800CC3C0 (332 bytes)
 * ROM: none (C helper)  heap_or_default
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static u32 pp_heap_or_default(u32 heap);
u32 pp_heap_alloc_top(u32 heap, u32 size);

static /* heap_or_default (C helper) */
u32 pp_heap_or_default(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return LD(g_heap.default_heap);
    }
}

/* heap_alloc_top @ 0x800CC3C0 */
u32 pp_heap_alloc_top(u32 heap, u32 size)
{
    {
        u32 n;
        u32 b;
        u32 total;
        u32 largest;
        u32 bs;
        rom_osRecvMesg(0x80152770u, 0, 1);
        total = 0;
        largest = 0;
        heap = pp_heap_or_default(heap);
        size = (size + 31) & (u32)~31;
        for (b = pp_ld_u32(heap + 12 /*Heap.last*/); b != 0; b = pp_ld_u32(b + 8 /*Block.prev*/))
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
                n = b + bs * 1u - size * 1u;
                bs = pp_ld_u32(b + 12 /*Block.size*/);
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
                pp_st_u32(n + 12 /*Block.size*/, size);
                pp_st_u32(n + 16 /*Block.owner*/, 0);
                pp_st_s8(n + 20 /*Block.used*/, 1);
                pp_st_u8(n + 21 /*Block.tag*/, 0);
                pp_st_u8(n + 22 /*Block.pad16*/ + 0 * 1u, 0);
                pp_st_u32(n + 0 /*Block.magic*/, 4275878552u);
                pp_st_u32(b + 4 /*Block.next*/, n);
                pp_st_u32(b + 12 /*Block.size*/, pp_ld_u32(b + 12 /*Block.size*/) - size - 32);
                b = n;
            }
        else
            {
                pp_st_u32(b + 16 /*Block.owner*/, 0);
                pp_st_s8(b + 20 /*Block.used*/, 1);
                pp_st_u8(b + 21 /*Block.tag*/, 0);
            }
        rom_osSendMesg(0x80152770u, 0, 0);
#ifdef PP_TRACE
        pp_trace_alloc(b + 32);
#endif
        return b + 32 * 1u;
    }
}

PPRet pp_thunk_heap_alloc_top(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_alloc_top(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc_top = { "heap_alloc_top", 0x800CC3C0u, "ii", 'i', 32, pp_thunk_heap_alloc_top, 'g' };
