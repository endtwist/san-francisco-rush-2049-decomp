/*
 * heap_handle_alloc — allocates a block and returns a handle to it.
 *
 * Under the heap lock it finds the first zero slot in the heap's chain of
 * handle tables, creating and zeroing a new table (count and slot array, tag 1
 * blocks) when all are full. It then allocates a block of the requested size
 * with the slot's address as the block owner and stores the payload address
 * in the slot. The return value is the slot address (the handle), not the
 * payload. heap_free and heap_compact later clear or rewrite the slot when the
 * block is freed or moved. The block payload is not cleared. A heap argument of
 * 0 selects the default heap at 0x801527C8. The file also holds private copies
 * of heap_resolve_arg and heap_block_alloc.
 *
 * ROM: 0x800974EC (416 bytes)
 * ROM: none (C helper)  heap_resolve_arg
 */
#include "pp_rt.h"

static u32 pp_heap_resolve_arg(u32 heap);
static u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);
u32 pp_heap_handle_alloc(u32 heap, u32 size);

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

/* heap_handle_alloc @ 0x800974EC */
u32 pp_heap_handle_alloc(u32 heap, u32 size)
{
    {
        u32 h;
        u32 slot;
        u32 t;
        u32 i;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        h = pp_heap_resolve_arg(heap);
        t = h + 24 /*Heap.tbl*/;
        if (pp_ld_u32(t + 4 /*HandleTable.slots*/) == 0)
            {
                pp_st_u32(t + 0 /*HandleTable.count*/, pp_ld_u16(h + 20 /*Heap.maxHandles*/));
                pp_st_u32(t + 4 /*HandleTable.slots*/, pp_heap_block_alloc(h, (u32)(pp_ld_u16(h + 20 /*Heap.maxHandles*/) * 4), 0, 1));
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(t + 4 /*HandleTable.slots*/)), pp_ai(0), pp_ai((u32)(pp_ld_u16(h + 20 /*Heap.maxHandles*/) * 4)));
                pp_st_u32(t + 8 /*HandleTable.next*/, 0);
            }
        i = 0;
        for (; ; )
            {
                slot = pp_ld_u32(t + 4 /*HandleTable.slots*/);
                for (; i < pp_ld_u32(t + 0 /*HandleTable.count*/); i++, ({ u32 _o = slot; slot += 4u; _o; }))
                    {
                        if (pp_ld_u32(slot) == 0)
                            {
                                break;
                            }
                    }
                if (i < pp_ld_u32(t + 0 /*HandleTable.count*/))
                    {
                        break;
                    }
                i = 0;
                if (pp_ld_u32(t + 8 /*HandleTable.next*/) == 0)
                    {
                        pp_st_u32(t + 8 /*HandleTable.next*/, pp_heap_block_alloc(h, 12, 0, 1));
                        pp_st_u32(pp_ld_u32(t + 8 /*HandleTable.next*/) + 0 /*HandleTable.count*/, pp_ld_u16(h + 20 /*Heap.maxHandles*/));
                        pp_st_u32(pp_ld_u32(t + 8 /*HandleTable.next*/) + 4 /*HandleTable.slots*/, pp_heap_block_alloc(h, (u32)(pp_ld_u16(h + 20 /*Heap.maxHandles*/) * 4), 0, 1));
                        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(pp_ld_u32(t + 8 /*HandleTable.next*/) + 4 /*HandleTable.slots*/)), pp_ai(0), pp_ai((u32)(pp_ld_u16(h + 20 /*Heap.maxHandles*/) * 4)));
                        pp_st_u32(pp_ld_u32(t + 8 /*HandleTable.next*/) + 8 /*HandleTable.next*/, 0);
                    }
                t = pp_ld_u32(t + 8 /*HandleTable.next*/);
            }
        pp_st_u32(slot, pp_heap_block_alloc(h, size, slot, 0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        return slot;
    }
}

PPRet pp_thunk_heap_handle_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_handle_alloc(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_handle_alloc = { "heap_handle_alloc", 0x800974ECu, "ii", 'i', 32, pp_thunk_heap_handle_alloc, 'g' };
