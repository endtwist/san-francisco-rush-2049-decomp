/*
 * heap_system_init — initialises the default heap and the heap lock.
 *
 * On its first call (guard byte at 0x80116488) it creates the heap lock, a
 * one-slot message queue at 0x80152770 (buffer 0x801527A0), and posts one
 * message so the lock starts free. It then sets up the default heap pointer
 * 0x801527C8: the heap header sits at the first 32-byte boundary at or after
 * 0x8017A640 and its end is the RAM size from 0x80000318 (with the top bit
 * set); when that end is at or above 0x80400001 (more than 4 MB of RAM) it also
 * sets the byte at 0x80156994. Finally heap_init(heap, count, a) builds the
 * heap. The file includes private copies of heap_block_alloc, heap_init and
 * heap_region_init (0x800E7D04).
 *
 * ROM: 0x800E7D0C (196 bytes)
 * ROM: none (C helper)  heap_region_init
 */
#include "pp_rt.h"

static u32 pp_heap_block_alloc(u32 heap, u32 size, u32 owner, s32 tag);
static void pp_heap_init(u32 heap, u16 count, u16 a);
static void pp_heap_region_init(void);
void pp_heap_system_init(u16 count, u16 a);

/* NOTE: the init-once flag is the byte at 0x80116488 */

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

static /* heap_init @ 0x800E7B44 */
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

static /* heap_region_init @ 0x800E7D04 */
void pp_heap_region_init(void)
{
    {
        u32 h;
        h = (0x8017A640u + 31) & (u32)~31;
        pp_st_u32(0x801527C8u, h);
        pp_st_u32(h + 16 /*Heap.end*/, pp_ld_u32(0x80000318u) | 2147483648u);
        if (pp_ld_u32(h + 16 /*Heap.end*/) >= 2151677953u)
            {
                pp_st_s8(0x80156994u, 1);
            }
    }
}

/* heap_system_init @ 0x800E7D0C */
void pp_heap_system_init(u16 count, u16 a)
{
    {
        if (pp_ld_s8(0x80116488u) == 0)
            {
                pp_st_s8(0x80116488u, 1);
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x80152770u), pp_ai(0x801527A0u), pp_ai(1));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
            }
        pp_heap_region_init();
        pp_heap_init(pp_ld_u32(0x801527C8u), count, a);
    }
}

PPRet pp_thunk_heap_system_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_system_init((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_system_init = { "heap_system_init", 0x800E7D0Cu, "ii", 'v', 32, pp_thunk_heap_system_init, 'g' };
