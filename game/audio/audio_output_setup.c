/*
 * audio_output_setup — returns the total free bytes of a heap.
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

static u32 pp_heap_or_default(u32 heap);
u32 pp_audio_output_setup(u32 heap);
static u32 pp_heap_free_bytes_sum(u32 heap);

static u32 pp_heap_or_default(u32 heap)
{
    {
        if (heap != 0)
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

u32 pp_audio_output_setup(u32 heap)
{
    {
        u32 sum;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(1));
        sum = pp_heap_free_bytes_sum(heap);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80152770u), pp_ai(0), pp_ai(0));
        return sum;
    }
}

PPRet pp_thunk_audio_output_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_audio_output_setup(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_audio_output_setup = { "audio_output_setup", 0x800BAF98u, "i", 'i', 32, pp_thunk_audio_output_setup, 'g' };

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
