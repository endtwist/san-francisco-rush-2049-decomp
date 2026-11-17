/*
 * heap_block_relocate — moves one movable block into an earlier free block.
 *
 * Under the heap lock it finds the heap and block for addr. It then scans the
 * heap from the first block for a free block that is at least as big as the
 * block (or the free block directly in front of it). If none is found it
 * returns. Otherwise it copies the header fields and moves the payload with
 * memmove, points the owner's handle slot at the new payload, splits off any
 * remainder of 64 bytes or more as a free block, and frees the old block with
 * heap_free. This is the same move heap_compact performs for each block.
 *
 * ROM: 0x800CB9D0 (516 bytes)
 */
#include "pp_rt.h"

void pp_heap_block_relocate(u32 addr);

/* heap_block_relocate @ 0x800CB9D0 */
void pp_heap_block_relocate(u32 addr)
{
    PP_FRAME(_fp, 32);
    {
        u32 heap;
        u32 old;
        u32 after;
        u32 n;
        u32 b;
        u32 next;
        u32 used;
        s32 adjacent;
        u32 size;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        heap = pp_call_i(0x80095F8Cu, "i", "heap_find", 1, pp_ai(addr));
        old = pp_call_i(0x80095EF4u, "iii", "heap_block_find", 3, pp_ai(heap), pp_ai(addr), pp_ai(0));
        after = pp_ld_u32(old + 4 /*Block.next*/);
        adjacent = 0;
        for (b = pp_ld_u32(heap + 8 /*Heap.first*/); b != 0; b = next)
            {
                if (b == old)
                    {
                        b = 0;
                        break;
                    }
                if (pp_ld_s8(b + 20 /*Block.used*/) != 0)
                    {
                        next = pp_ld_u32(b + 4 /*Block.next*/);
                    }
                else
                    {
                        if (pp_ld_u32(b + 12 /*Block.size*/) >= pp_ld_u32(old + 12 /*Block.size*/))
                            {
                                break;
                            }
                        next = pp_ld_u32(b + 4 /*Block.next*/);
                        if (old == next)
                            {
                                adjacent = 1;
                                break;
                            }
                    }
            }
        if (b == 0)
            {
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
                return;
            }
        pp_st_u32(b + 16 /*Block.owner*/, pp_ld_u32(old + 16 /*Block.owner*/));
        pp_st_u32(pp_ld_u32(b + 16 /*Block.owner*/), b + 32 * 1u);
        pp_st_s8(b + 20 /*Block.used*/, 1);
        pp_st_s8(b + 21 /*Block.tag*/, pp_ld_s8(old + 21 /*Block.tag*/));
        pp_st_u8(b + 22 /*Block.count*/, pp_ld_u8(old + 22 /*Block.count*/));
        size = pp_ld_u32(old + 12 /*Block.size*/);
        pp_st_u32(old + 16 /*Block.owner*/, 0);
        pp_call_i(0x800A47C0u, "iii", "memmove", 3, pp_ai(b + 32 * 1u), pp_ai(old + 32 * 1u), pp_ai(pp_ld_u32(old + 12 /*Block.size*/)));
        if (adjacent || pp_ld_u32(b + 12 /*Block.size*/) - size >= 64)
            {
                n = b + size * 1u + 32 * 1u;
                if (adjacent)
                    {
                        pp_st_u32(n + 4 /*Block.next*/, after);
                    }
                else
                    {
                        pp_st_u32(n + 4 /*Block.next*/, pp_ld_u32(b + 4 /*Block.next*/));
                    }
                if (pp_ld_u32(n + 4 /*Block.next*/) != 0)
                    {
                        pp_st_u32(pp_ld_u32(n + 4 /*Block.next*/) + 8 /*Block.prev*/, n);
                    }
                else
                    {
                        pp_st_u32(heap + 12 /*Heap.last*/, n);
                    }
                pp_st_u32(n + 8 /*Block.prev*/, b);
                if (adjacent)
                    {
                        used = 0;
                    }
                else
                    {
                        used = size + 32;
                    }
                pp_st_u32(n + 12 /*Block.size*/, pp_ld_u32(b + 12 /*Block.size*/) - used);
                pp_st_u32(n + 16 /*Block.owner*/, 0);
                pp_st_s8(n + 20 /*Block.used*/, (s8)adjacent);
                pp_st_s8(n + 21 /*Block.tag*/, 0);
                pp_st_u8(n + 22 /*Block.count*/, 0);
                pp_st_u32(n + 0 /*Block.magic*/, 4275878552u);
                pp_st_u32(b + 4 /*Block.next*/, n);
                pp_st_u32(b + 12 /*Block.size*/, size);
                if (adjacent)
                    {
                        old = n;
                    }
            }
        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(old + 32 * 1u), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_heap_block_relocate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_block_relocate(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_block_relocate = { "heap_block_relocate", 0x800CB9D0u, "i", 'v', 32, pp_thunk_heap_block_relocate, 'g' };
