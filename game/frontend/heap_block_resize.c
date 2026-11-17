/*
 * heap_block_resize — resizes an allocated heap block in place.
 *
 * Takes the heap lock (0x80152770), rounds the wanted size up to 32 bytes, finds the heap and block that hold the address and, when the block is large enough, splits off the surplus
 * (when it is at least 64 bytes) as a new free block; otherwise it grows into a free neighbouring block when there is room.
 *
 * ROM: 0x800CBBD4 (564 bytes)
 */
#include "pp_rt.h"

static u32 pp_heap_find(u32 arg0);
static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);
void pp_heap_block_resize(u32 address, u32 desired);

static
u32 pp_heap_find(u32 arg0)
{
    {
        s32 var_v0;
        s32 var_v1;
        var_v0 = pp_ld_s32(0x801527C8u);
        var_v1 = 0;
        if (var_v0 != 0)
            {
                do
                    {
                        if (arg0 >= pp_ld_u32((u32)var_v0 + 8 * 1u) && arg0 < pp_ld_u32((u32)var_v0 + 16 * 1u))
                            {
                                var_v1 = var_v0;
                            }
                        var_v0 = pp_ld_s32((u32)var_v0 + 4 * 1u);
                    }
                while (var_v0 != 0);
            }
        return (u32)var_v1;
    }
}

static
u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag)
{
    {
        u32 p;
        u32 b;
        p = heap + 24 /*Heap.pool*/;
        while (1)
            {
                if (p == 0 || pp_ld_u32(p + 4 /*Pool.base*/) == 0)
                    break;
                if (addr >= pp_ld_u32(p + 4 /*Pool.base*/) && addr < pp_ld_u32(p + 4 /*Pool.base*/) + (u32)pp_ld_s32(p + 0 /*Pool.count*/) * 4u)
                    {
                        addr = pp_ld_u32(addr);
                        break;
                    }
                p = pp_ld_u32(p + 8 /*Pool.next*/);
            }
        b = pp_ld_u32(heap + 8 /*Heap.blocks*/);
        while (b != 0)
            {
                if (tag != pp_ld_s8(b + 21 /*Block.tag*/) || addr < b || (pp_ld_u32(b + 4 /*Block.next*/) != 0 && addr >= pp_ld_u32(b + 4 /*Block.next*/)))
                    {
                        b = pp_ld_u32(b + 4 /*Block.next*/);
                    }
                else
                    break;
            }
        return b;
    }
}

void pp_heap_block_resize(u32 address, u32 desired)
{
    {
        u32 heap;
        u32 block;
        u32 next;
        u32 moved;
        u32 size;
        u32 nsize;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        desired = (desired + 31) & ~31u;
        heap = pp_heap_find(address);
        block = pp_heap_block_find(heap, address, 0);
        size = pp_ld_u32(block + 12 /*MBlock.size*/);
        if (size >= desired)
            {
                next = pp_ld_u32(block + 4 /*MBlock.next*/);
                if (pp_ld_u32(block + 4 /*MBlock.next*/) == 0 || pp_ld_s8(next + 20 /*MBlock.used*/) != 0)
                    {
                        if (size - desired >= 64)
                            {
                                moved = block + desired * 1u + 32 * 1u;
                                pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(block + 4 /*MBlock.next*/));
                                if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                                    {
                                        pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                                    }
                                else
                                    {
                                        pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                                    }
                                pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                                pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) - desired - 32);
                                pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                                pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                                pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                                pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                                pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                                pp_st_u32(block + 4 /*MBlock.next*/, moved);
                                pp_st_u32(block + 12 /*MBlock.size*/, desired);
                            }
                    }
                else
                    {
                        if (size - desired >= 32)
                            {
                                moved = block + desired * 1u + 32 * 1u;
                                pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                                if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                                    {
                                        pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                                    }
                                else
                                    {
                                        pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                                    }
                                pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                                pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) - desired + pp_ld_u32(next + 12 /*MBlock.size*/));
                                pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                                pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                                pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                                pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                                pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                                pp_st_u32(block + 4 /*MBlock.next*/, moved);
                                pp_st_u32(block + 12 /*MBlock.size*/, desired);
                            }
                    }
            }
        else
            {
                next = pp_ld_u32(block + 4 /*MBlock.next*/);
                nsize = pp_ld_u32(next + 12 /*MBlock.size*/);
                if (nsize - desired + size < 32)
                    {
                        pp_st_u32(block + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                        if (pp_ld_u32(block + 4 /*MBlock.next*/) != 0)
                            {
                                pp_st_u32(pp_ld_u32(block + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, block);
                            }
                        else
                            {
                                pp_st_u32(heap + 12 /*MHeap.tail*/, block);
                            }
                        desired = pp_ld_u32(block + 12 /*MBlock.size*/) + pp_ld_u32(next + 12 /*MBlock.size*/) + 32;
                    }
                else
                    {
                        moved = block + desired * 1u + 32 * 1u;
                        pp_st_u32(moved + 4 /*MBlock.next*/, pp_ld_u32(next + 4 /*MBlock.next*/));
                        if (pp_ld_u32(moved + 4 /*MBlock.next*/) != 0)
                            {
                                pp_st_u32(pp_ld_u32(moved + 4 /*MBlock.next*/) + 8 /*MBlock.prev*/, moved);
                            }
                        else
                            {
                                pp_st_u32(heap + 12 /*MHeap.tail*/, moved);
                            }
                        pp_st_u32(moved + 8 /*MBlock.prev*/, block);
                        pp_st_u32(moved + 12 /*MBlock.size*/, pp_ld_u32(block + 12 /*MBlock.size*/) + pp_ld_u32(next + 12 /*MBlock.size*/) - desired);
                        pp_st_u32(moved + 16 /*MBlock.owner*/, 0);
                        pp_st_s8(moved + 20 /*MBlock.used*/, 0);
                        pp_st_s8(moved + 21 /*MBlock.tag*/, 0);
                        pp_st_u8(moved + 22 /*MBlock.count*/, 0);
                        pp_st_u32(moved + 0 /*MBlock.magic*/, 4275878552u);
                        pp_st_u32(block + 4 /*MBlock.next*/, moved);
                    }
                pp_st_u32(block + 12 /*MBlock.size*/, desired);
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_heap_block_resize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_resize(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_resize = { "heap_block_resize", 0x800CBBD4u, "ii", 'v', 32, pp_thunk_heap_block_resize, 'g' };
