/*
 * heap_alloc_at — claims a heap block at a fixed address.
 *
 * Under the heap lock it finds the heap that contains addr and the block that
 * holds addr, writes a new used block header at addr - 32 (owner 0, tag 0) and
 * returns the payload address (addr). A gap in front of the new block of 64
 * bytes or more stays behind as a free block; a smaller gap is added to the
 * preceding block. Space after the new block is split off as a free block when
 * at least 64 bytes remain. The size is rounded up to 32. The overlay loader
 * uses it to reserve an overlay's load area.
 *
 * ROM: 0x800A0FDC (520 bytes)
 */
#include "pp_rt.h"

u32 pp_heap_alloc_at(u32 addr, u32 size);

/* heap_alloc_at @ 0x800A0FDC */
u32 pp_heap_alloc_at(u32 addr, u32 size)
{
    {
        u32 heap;
        u32 b;
        u32 n;
        u32 before;
        u32 prev;
        s32 unused1;
        s32 unused2;
        s32 unused3;
        s32 unused4;
        s32 unused5;
        u32 result;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        heap = pp_call_i(0x80095F8Cu, "i", "heap_find", 1, pp_ai(addr));
        size = (size + 31) & (u32)~31;
        for (b = pp_ld_u32(heap + 8 /*Heap.first*/); b != 0; b = pp_ld_u32(b + 4 /*Block.next*/))
            {
                if (addr >= b && (addr < pp_ld_u32(b + 4 /*Block.next*/) || pp_ld_u32(b + 4 /*Block.next*/) == 0))
                    {
                        if (b + pp_ld_u32(b + 12 /*Block.size*/) + 32 < addr + size)
                            {
                            }
                        break;
                    }
            }
        result = b + 32 * 1u;
        if (addr != result)
            {
                n = addr - 32;
                pp_st_u32(n + 4 /*Block.next*/, pp_ld_u32(b + 4 /*Block.next*/));
                if (pp_ld_u32(n + 4 /*Block.next*/) != 0)
                    {
                        pp_st_u32(pp_ld_u32(n + 4 /*Block.next*/) + 8 /*Block.prev*/, n);
                    }
                else
                    {
                        pp_st_u32(heap + 12 /*Heap.last*/, n);
                    }
                pp_st_u32(n + 16 /*Block.owner*/, 0);
                pp_st_s8(n + 20 /*Block.used*/, 1);
                pp_st_u8(n + 21 /*Block.tag*/, 0);
                pp_st_u8(n + 22 /*Block.pad16*/ + 0 * 1u, 0);
                pp_st_u32(n + 0 /*Block.magic*/, 4275878552u);
                before = addr - b - 32;
                pp_st_u32(n + 12 /*Block.size*/, pp_ld_u32(b + 12 /*Block.size*/) - before);
                if (before >= 64)
                    {
                        pp_st_u32(n + 8 /*Block.prev*/, b);
                        pp_st_u32(b + 4 /*Block.next*/, n);
                        pp_st_u32(b + 12 /*Block.size*/, pp_ld_u32(b + 12 /*Block.size*/) - pp_ld_u32(n + 12 /*Block.size*/) - 32);
                    }
                else
                    {
                        prev = pp_ld_u32(b + 8 /*Block.prev*/);
                        pp_st_u32(n + 8 /*Block.prev*/, prev);
                        pp_st_u32(pp_ld_u32(b + 8 /*Block.prev*/) + 4 /*Block.next*/, n);
                        prev = pp_ld_u32(b + 8 /*Block.prev*/);
                        pp_st_u32(prev + 12 /*Block.size*/, pp_ld_u32(prev + 12 /*Block.size*/) + addr - b - 32);
                    }
                b = n;
                result = b + 32 * 1u;
            }
        if (pp_ld_u32(b + 12 /*Block.size*/) - size >= 64)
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
        pp_st_u32(b + 16 /*Block.owner*/, 0);
        pp_st_s8(b + 20 /*Block.used*/, 1);
        pp_st_u8(b + 21 /*Block.tag*/, 0);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        return result;
    }
}

PPRet pp_thunk_heap_alloc_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_alloc_at(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc_at = { "heap_alloc_at", 0x800A0FDCu, "ii", 'i', 32, pp_thunk_heap_alloc_at, 'g' };
