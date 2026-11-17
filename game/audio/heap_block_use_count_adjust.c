/*
 * heap_block_use_count_adjust — raises or lowers the use count of a heap block.
 *
 * Under the heap lock (queue 0x80152770) it finds the heap containing the
 * address (heap_find, over the heap list at *0x801527C8) and its tag-0 block
 * (heap_block_find). If the block's word at +16 is non-zero nothing changes.
 * Otherwise byte +22 of the block is decremented when the second argument is
 * non-zero (stopping at 0) and incremented otherwise (stopping at 255). Nothing
 * here concerns audio loops.
 *
 * heap_block_find first walks the heap's pools (from +24, base at +4, count at
 * +0 words, next at +8): an address inside a pool's table is replaced by the
 * word stored there. It then returns the block of the given tag whose range
 * holds the address.
 *
 * ROM: 0x800962D4 (184 bytes)
 * ROM: 0x80095F8C (76 bytes)  heap_find
 * ROM: 0x80095EF4 (152 bytes)  heap_block_find
 */
#include "pp_rt.h"

static u32 pp_heap_find(u32 arg0);
static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag);
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);

static u32 pp_heap_find(u32 arg0)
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

static u32 pp_heap_block_find(u32 heap, u32 addr, s32 tag)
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

void pp_heap_block_use_count_adjust(u32 address, s32 decrement)
{
    {
        u32 owner;
        u32 block;
        s32 count;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        owner = pp_heap_find(address);
        block = pp_heap_block_find(owner, address, 0);
        if (pp_ld_u32(block + 16 * 1u) != 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                return;
            }
        if (decrement)
            {
                count = pp_ld_u8(block + 22 * 1u);
                if (count > 0)
                    pp_st_u8(block + 22 * 1u, (u8)(count - 1));
            }
        else
            {
                count = pp_ld_u8(block + 22 * 1u);
                if (count < 255)
                    pp_st_u8(block + 22 * 1u, (u8)(count + 1));
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_heap_block_use_count_adjust(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_use_count_adjust(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_use_count_adjust = { "heap_block_use_count_adjust", 0x800962D4u, "ii", 'v', 32, pp_thunk_heap_block_use_count_adjust, 'g' };
