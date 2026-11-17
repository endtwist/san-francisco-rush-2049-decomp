/*
 * heap_init — sets up a heap header and its single free block.
 *
 * Expects heap+16 (the end address) to be filled in already. Writes the header
 * magic 0xFEDCBA98, a null next heap, and puts the first block at
 * (heap + 67) & ~31 (the first 32-byte boundary after the header), spanning to
 * the end as one free block (size = end - first - 32). Sets the last block, the
 * handle limit (+20, the third argument) and the first handle table's count
 * (the second argument). When count is above 0 it allocates the slot array
 * (count * 4 bytes, tag 1) and zeroes it; otherwise the slot pointer is null.
 * The file includes a private copy of heap_block_alloc.
 *
 * ROM: 0x800E7B44 (232 bytes)
 */
#include "pp_rt.h"

static u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);
void pp_heap_init(u32 heap, u16 count, u16 a);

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

/* heap_init @ 0x800E7B44 */
void pp_heap_init(u32 heap, u16 count, u16 a)
{
    {
        if (a == 0)
            {
            }
        pp_st_u32(heap + 0 /*Heap.magic*/, 4275878552u);
        pp_st_u32(heap + 4 /*Heap.next*/, 0);
        pp_st_u32(heap + 8 /*Heap.first*/, (heap + 67) & (u32)~31);
        pp_st_u32(pp_ld_u32(heap + 8 /*Heap.first*/) + 0 /*Block.magic*/, 4275878552u);
        pp_st_u32(pp_ld_u32(heap + 8 /*Heap.first*/) + 4 /*Block.next*/, 0);
        pp_st_u32(pp_ld_u32(heap + 8 /*Heap.first*/) + 8 /*Block.prev*/, 0);
        pp_st_u32(pp_ld_u32(heap + 8 /*Heap.first*/) + 12 /*Block.size*/, pp_ld_u32(heap + 16 /*Heap.end*/) - pp_ld_u32(heap + 8 /*Heap.first*/) - 32);
        pp_st_u32(pp_ld_u32(heap + 8 /*Heap.first*/) + 16 /*Block.owner*/, 0);
        pp_st_s8(pp_ld_u32(heap + 8 /*Heap.first*/) + 20 /*Block.used*/, 0);
        pp_st_u8(pp_ld_u32(heap + 8 /*Heap.first*/) + 21 /*Block.tag*/, 0);
        pp_st_u8(pp_ld_u32(heap + 8 /*Heap.first*/) + 22 /*Block.pad16*/ + 0 * 1u, 0);
        pp_st_u32(heap + 12 /*Heap.last*/, pp_ld_u32(heap + 8 /*Heap.first*/));
        pp_st_u32(heap + 24 /*Heap.tbl*/ + 0 /*HandleTable.count*/, count);
        pp_st_u16(heap + 20 /*Heap.maxHandles*/, a);
        pp_st_u32(heap + 24 /*Heap.tbl*/ + 8 /*HandleTable.next*/, 0);
        if (count > 0)
            {
                pp_st_u32(heap + 24 /*Heap.tbl*/ + 4 /*HandleTable.slots*/, pp_heap_block_alloc(heap, (u32)(count * 4), 0, 1));
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(heap + 24 /*Heap.tbl*/ + 4 /*HandleTable.slots*/)), pp_ai(0), pp_ai((u32)(count * 4)));
            }
        else
            {
                pp_st_u32(heap + 24 /*Heap.tbl*/ + 4 /*HandleTable.slots*/, 0);
            }
    }
}

PPRet pp_thunk_heap_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_init(a[0].v.i, (u16)a[1].v.i, (u16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_heap_init = { "heap_init", 0x800E7B44u, "iii", 'v', 32, pp_thunk_heap_init, 'g' };
