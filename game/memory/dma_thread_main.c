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
 * dc-park: yes   (a thread main that never returns: a case ends at the first blocking osRecvMesg the recorded call log has no answer for)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"

void pp_dma_thread_main(s32 arg0);

/* dma_thread_main @ 0x8008AC74 */
void pp_dma_thread_main(s32 arg0)
{
    rom_osCreateMesgQueue(0x80153E68u, 0x80153EF0u, 1);
    unk_80153F10.unk_0 = 0;
    for (; ; ) {
        rom_osRecvMesg(0x80153E68u, 0, 1);
        if (dma_list_next() == 0) {
            unk_80153F10.unk_0 = 0;
            rom_osSendMesg(unk_80153F1C, 0, 1);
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
