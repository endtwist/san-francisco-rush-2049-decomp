/*
 * dma_thread_main — body of the DMA-list thread.
 *
 * Creates the one-slot message queue at 0x80153E68 (buffer 0x80153EF0) and
 * clears the list-active byte at 0x80153F10, then loops forever: block on the
 * queue (a PI transfer finished), call dma_list_next, and when it reports the
 * list done (returns 0) clear the active byte and post a message to the
 * completion queue stored at 0x80153F10+12. The argument is ignored.
 *
 * ROM: 0x8008AC74 (144 bytes)
 */
#include "pp_rt.h"

void pp_dma_thread_main(s32 arg0);

/* dma_thread_main @ 0x8008AC74 */
void pp_dma_thread_main(s32 arg0)
{
    {
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x80153E68u), pp_ai(0x80153EF0u), pp_ai(1));
        pp_st_s8(0x80153F10u + 0 * 1u, 0);
        for (; ; )
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80153E68u), pp_ai(0), pp_ai(1));
                if ((s32)pp_call_i(0x8008ABE4u, "", "dma_list_next", 0) == 0)
                    {
                        pp_st_s8(0x80153F10u + 0 * 1u, 0);
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(pp_ld_u32(0x80153F10u + 12 * 1u)), pp_ai(0), pp_ai(1));
                    }
            }
    }
}

PPRet pp_thunk_dma_thread_main(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_dma_thread_main((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_dma_thread_main = { "dma_thread_main", 0x8008AC74u, "i", 'v', 32, pp_thunk_dma_thread_main, 'g' };
