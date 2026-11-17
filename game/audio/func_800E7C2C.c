/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E7C2C
 *   ROM addr : 0x800E7C2C   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/func_800E7C2C.c (see docs/058). */
#include "pp_rt.h"

static u32 pp_func_80097468(u32 heap);
static u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);
static void pp_heap_init(u32 heap, u16 count, u16 a);
u32 pp_func_800E7C2C(u32 heap, u32 size, u16 count, u16 a);

static /* func_80097468 @ 0x80097468: mechanically ported by port.py */
u32 pp_func_80097468(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

static /* audio_helper @ 0x80097384: mechanically ported by port.py */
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

static /* heap_init @ 0x800E7B44: mechanically ported by port.py */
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

/* func_800E7C2C @ 0x800E7C2C: mechanically ported by port.py */
u32 pp_func_800E7C2C(u32 heap, u32 size, u16 count, u16 a)
{
    {
        u32 h;
        u32 p;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        h = pp_heap_block_alloc(pp_func_80097468(heap), size + 64, 0, 1);
        pp_st_u32(h + 16 /*Heap.end*/, h + ((size + 95) & (u32)~31));
        pp_heap_init(h, count, a);
        for (p = pp_ld_u32(0x801527C8u); p != 0; p = pp_ld_u32(p + 4 /*Heap.next*/))
            {
                if (pp_ld_u32(p + 4 /*Heap.next*/) == 0)
                    {
                        pp_st_u32(p + 4 /*Heap.next*/, h);
                        break;
                    }
            }
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        return h;
    }
}

PPRet pp_thunk_func_800E7C2C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800E7C2C(a[0].v.i, a[1].v.i, (u16)a[2].v.i, (u16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E7C2C = { "func_800E7C2C", 0x800E7C2Cu, "iiii", 'i', 32, pp_thunk_func_800E7C2C, 'g' };
