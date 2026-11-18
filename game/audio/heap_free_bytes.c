/*
 * heap_free_bytes — returns the total free bytes of a heap.
 *
 * Under the heap lock (queue 0x80152770) it adds up the sizes (+12) of every
 * block of the heap whose used byte (+20) is 0 and returns the sum; an argument
 * of 0 selects the default heap at *0x801527C8. Nothing here concerns audio
 * output.
 *
 * ROM: 0x800BAF98 (148 bytes)
 * ROM: none (C helper)  heap_or_default, heap_free_bytes_sum
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static u32 pp_heap_or_default(u32 heap);
u32 pp_heap_free_bytes(u32 heap);
static u32 pp_heap_free_bytes_sum(u32 heap);

static u32 pp_heap_or_default(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return LD(g_heap.default_heap);
    }
}

u32 pp_heap_free_bytes(u32 heap)
{
    {
        u32 sum;
        rom_osRecvMesg(0x80152770u, 0, 1);
        sum = pp_heap_free_bytes_sum(heap);
        rom_osSendMesg(0x80152770u, 0, 0);
        return sum;
    }
}

PPRet pp_thunk_heap_free_bytes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_free_bytes(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free_bytes = { "heap_free_bytes", 0x800BAF98u, "i", 'i', 32, pp_thunk_heap_free_bytes, 'g' };

static u32 pp_heap_free_bytes_sum(u32 heap)
{
    {
        u32 sum;
        u32 block;
        block = pp_ld_u32(pp_heap_or_default(heap) + 8 /*Heap.first*/);
        sum = 0;
        while (block != 0)
            {
                if (pp_ld_s8(block + 20 /*Block.used*/) == 0)
                    {
                        sum = sum + pp_ld_u32(block + 12 /*Block.size*/);
                    }
                block = pp_ld_u32(block + 4 /*Block.next*/);
            }
        return sum;
    }
}
