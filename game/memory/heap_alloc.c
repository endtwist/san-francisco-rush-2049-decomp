/*
 * heap_alloc — allocates a block from a heap under the heap lock.
 *
 * Takes the heap lock (message queue 0x80152770), calls the first-fit allocator
 * heap_block_alloc with owner 0 and tag 0, releases the lock and returns the
 * payload address. A heap argument of 0 selects the default heap at 0x801527C8.
 * The file also holds private copies of heap_resolve_arg (0x80097468, returns
 * the argument or the default heap) and heap_block_alloc (0x80097384).
 *
 * ROM: 0x80097470 (124 bytes)
 * ROM: none (C helper)  heap_resolve_arg
 */
#include "pp_rt.h"

static u32 pp_heap_resolve_arg(u32 heap);
static u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);
u32 pp_heap_alloc(u32 heap, u32 size);

static /* heap_resolve_arg @ 0x80097468 */
u32 pp_heap_resolve_arg(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

static /* heap_block_alloc @ 0x80097384 */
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
        return b + 32 * 1u;
    }
}

/* heap_alloc @ 0x80097470 */
u32 pp_heap_alloc(u32 heap, u32 size)
{
    {
        u32 p;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        p = pp_heap_block_alloc(pp_heap_resolve_arg(heap), size, 0, 0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        return p;
    }
}

PPRet pp_thunk_heap_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_alloc(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc = { "heap_alloc", 0x80097470u, "ii", 'i', 32, pp_thunk_heap_alloc, 'g' };
