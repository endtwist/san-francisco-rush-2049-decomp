/*
 * dma_list_start — starts a DMA list.
 *
 * If arg1 (the request count) is non-zero it fills the list descriptor at
 * 0x80153F10: request array arg0 (+8), count arg1 (+2), completion queue arg2
 * (+12), next index 0 (+4) and the active byte (+0) set to 1, then calls
 * dma_list_next to start the first request. Always returns 1.
 *
 * ROM: 0x8010FD1C (68 bytes)
 * Native: the state is the unk_80153F10 block (active, count) and the three words around it (id, source, aux).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_dma_list_next(void);

s32 pp_dma_list_start(const PiRequest *arg0, s32 arg1, OSMesgQueue *done);
extern OSMesgQueue *dma_list_done;   /* dma_list_next.c */

/* Starts a DMA list when `arg1` (the list id) is nonzero: records source `arg0`, id, the completion queue `done` (a platform queue: the model word unk_80153F1C that held its address is no longer written), count 0, active = 1 and runs the first step. Always returns 1. */
s32 pp_dma_list_start(const PiRequest *arg0, s32 arg1, OSMesgQueue *done)
{
    if (arg1 != 0) {
        unk_80153F18 = (PiRequest *)arg0;
        unk_80153F12 = (u16)arg1;
        dma_list_done = done;
        unk_80153F10.unk_4 = 0;
        unk_80153F10.unk_0 = 1;
        pp_dma_list_next();
    }
    return 1;
}

PPRet pp_thunk_dma_list_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dma_list_start((const PiRequest *)nat_map_host(a[0].v.i), (s32)a[1].v.i, (OSMesgQueue *)nat_map_host(a[2].v.i));
    return r;
}
const PPPortInfo pp_info_dma_list_start = { "dma_list_start", 0x8010FD1Cu, "iii", 'i', 32, pp_thunk_dma_list_start, 'g' };
