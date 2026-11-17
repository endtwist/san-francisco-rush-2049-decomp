/*
 * heap_compact — reclaims unreferenced blocks and packs movable blocks down.
 *
 * Under the heap lock it makes two passes over a heap (0 selects the default
 * heap at 0x801527C8). Pass 1 frees every used block that has no owner slot,
 * no lock count and tag 0 (so a plain heap_alloc block survives only while it
 * is locked or tagged). Pass 2 takes each used, unlocked block that has an
 * owner slot, looks for a free block earlier in the heap that is big enough
 * (or directly in front of it), moves the payload there with memmove, writes
 * the new payload address through the owner slot, splits off a remainder of 64
 * bytes or more as a free block, and frees the old block. The file includes a
 * private copy of heap_resolve_arg (0x800A51D8).
 *
 * ROM: 0x800A51E0 (680 bytes)
 * ROM: none (C helper)  heap_resolve_arg_compact
 */
#include "pp_rt.h"

static u32 pp_heap_resolve_arg_compact(u32 heap);
void pp_heap_compact(u32 hint);

static /* heap_resolve_arg_compact @ 0x800A51D8 */
u32 pp_heap_resolve_arg_compact(u32 heap)
{
    {
        if (heap)
            return heap;
        return pp_ld_u32(0x801527C8u);
    }
}

/* heap_compact @ 0x800A51E0 */
void pp_heap_compact(u32 hint)
{
    {
        u32 heap;
        u32 block;
        u32 cursor;
        u32 after;
        u32 tail;
        u32 previous;
        u32 next;
        s32 adjacent;
        u32 size;
        u32 difference;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        heap = pp_heap_resolve_arg_compact(hint);
        block = pp_ld_u32(heap + 8 /*Heap.first*/);
        while (block != 0)
            {
                if (pp_ld_s8(block + 20 /*Block.used*/) && !pp_ld_u8(block + 22 /*Block.lock*/) && !pp_ld_u32(block + 16 /*Block.ref*/) && !pp_ld_s8(block + 21 /*Block.tag*/))
                    {
                        pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(block + 32 * 1u), pp_ai(0));
                        block = pp_ld_u32(heap + 8 /*Heap.first*/);
                    }
                block = pp_ld_u32(block + 4 /*Block.next*/);
            }
        block = pp_ld_u32(heap + 8 /*Heap.first*/);
        while (block != 0)
            {
                after = pp_ld_u32(block + 4 /*Block.next*/);
                if (pp_ld_s8(block + 20 /*Block.used*/) && pp_ld_u32(block + 16 /*Block.ref*/) && !pp_ld_u8(block + 22 /*Block.lock*/))
                    {
                        cursor = pp_ld_u32(heap + 8 /*Heap.first*/);
                        adjacent = 0;
                        while (cursor != 0)
                            {
                                if (cursor == block)
                                    {
                                        cursor = 0;
                                        break;
                                    }
                                if (pp_ld_s8(cursor + 20 /*Block.used*/))
                                    {
                                        next = pp_ld_u32(cursor + 4 /*Block.next*/);
                                    }
                                else
                                    {
                                        if (pp_ld_u32(cursor + 12 /*Block.size*/) >= pp_ld_u32(block + 12 /*Block.size*/))
                                            break;
                                        next = pp_ld_u32(cursor + 4 /*Block.next*/);
                                        if (block == next)
                                            {
                                                adjacent = 1;
                                                break;
                                            }
                                    }
                                cursor = next;
                            }
                        if (cursor != 0)
                            {
                                pp_st_u32(cursor + 16 /*Block.ref*/, pp_ld_u32(block + 16 /*Block.ref*/));
                                pp_st_u32(pp_ld_u32(cursor + 16 /*Block.ref*/), cursor + 32 * 1u);
                                pp_st_s8(cursor + 20 /*Block.used*/, 1);
                                pp_st_s8(cursor + 21 /*Block.tag*/, pp_ld_s8(block + 21 /*Block.tag*/));
                                pp_st_u8(cursor + 22 /*Block.lock*/, pp_ld_u8(block + 22 /*Block.lock*/));
                                size = pp_ld_u32(block + 12 /*Block.size*/);
                                pp_st_u32(block + 16 /*Block.ref*/, 0);
                                pp_call_i(0x800A47C0u, "iii", "memmove", 3, pp_ai(cursor + 32 * 1u), pp_ai(block + 32 * 1u), pp_ai(pp_ld_u32(block + 12 /*Block.size*/)));
                                if (adjacent || pp_ld_u32(cursor + 12 /*Block.size*/) - size >= 64)
                                    {
                                        tail = cursor + size * 1u + 32 * 1u;
                                        if (adjacent)
                                            pp_st_u32(tail + 4 /*Block.next*/, after);
                                        else
                                            pp_st_u32(tail + 4 /*Block.next*/, pp_ld_u32(cursor + 4 /*Block.next*/));
                                        if (pp_ld_u32(tail + 4 /*Block.next*/) != 0)
                                            pp_st_u32(pp_ld_u32(tail + 4 /*Block.next*/) + 8 /*Block.prev*/, tail);
                                        else
                                            pp_st_u32(heap + 12 /*Heap.last*/, tail);
                                        pp_st_u32(tail + 8 /*Block.prev*/, cursor);
                                        if (adjacent)
                                            difference = 0;
                                        else
                                            difference = size + 32;
                                        pp_st_u32(tail + 12 /*Block.size*/, pp_ld_u32(cursor + 12 /*Block.size*/) - difference);
                                        pp_st_u32(tail + 16 /*Block.ref*/, 0);
                                        pp_st_s8(tail + 20 /*Block.used*/, (s8)adjacent);
                                        pp_st_s8(tail + 21 /*Block.tag*/, 0);
                                        pp_st_u8(tail + 22 /*Block.lock*/, 0);
                                        pp_st_u32(tail + 0 /*Block.magic*/, 4275878552u);
                                        pp_st_u32(cursor + 4 /*Block.next*/, tail);
                                        pp_st_u32(cursor + 12 /*Block.size*/, size);
                                        if (adjacent)
                                            block = tail;
                                    }
                                previous = pp_ld_u32(block + 8 /*Block.prev*/);
                                pp_call_v(0x80095FD8u, "ii", "heap_free", 2, pp_ai(block + 32 * 1u), pp_ai(0));
                                if (pp_ld_u32(after + 0 /*Block.magic*/) != 4275878552u)
                                    {
                                        if (pp_ld_u32(block + 0 /*Block.magic*/) != 4275878552u)
                                            after = pp_ld_u32(previous + 4 /*Block.next*/);
                                        else
                                            after = pp_ld_u32(block + 4 /*Block.next*/);
                                    }
                            }
                    }
                block = after;
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_heap_compact(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_compact(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_compact = { "heap_compact", 0x800A51E0u, "i", 'v', 32, pp_thunk_heap_compact, 'g' };
