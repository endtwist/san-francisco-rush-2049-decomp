/*
 * nat_pireq.h -- the PI DMA request list as the thunks of its converted writers see it (harness glue, not game code).
 *
 * `recs` (0x8003802C) points at the array hw_dma_init allocated: two requests per DMA slot, `nrec` of them in use. A converted function writes
 * `recs[nrec]`. The state module makes one PiRequest object of the pointee, not the array, so under the harness the thunk reads the entries
 * the call can reach (nrec + `more`) out of the state into a host array, points `recs` at it for the call and writes the changed words back.
 * In the end state `recs` is the allocator's array and this header is gone.
 */
#ifndef NAT_PIREQ_H
#define NAT_PIREQ_H
#include <stdlib.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"

typedef struct NatPiWindow {
    PiRequest *saved;
    u32 base;
    u32 words;
    u32 *window;
    u32 *orig;
} NatPiWindow;

static inline void nat_pireq_open(NatPiWindow *w, u32 more)
{
    u32 i;
    w->saved = recs;
    w->base = recs != NULL ? nat_map_n64(recs) : 0;
    w->words = 3u * ((u32)nrec + more);
    w->window = NULL;
    w->orig = NULL;
    if (w->base != 0) {
        w->window = (u32 *)calloc(w->words, sizeof *w->window);
        w->orig = (u32 *)calloc(w->words, sizeof *w->orig);
        for (i = 0; i < w->words; i++)
            w->window[i] = w->orig[i] = nat_word_get(w->base + 4u * i);
        recs = (PiRequest *)w->window;
    }
}

static inline void nat_pireq_close(NatPiWindow *w)
{
    u32 i;
    if (w->window != NULL) {
        recs = w->saved;
        for (i = 0; i < w->words; i++)
            if (w->window[i] != w->orig[i])
                nat_word_put(w->base + 4u * i, w->window[i]);
        free(w->window);
        free(w->orig);
    }
}
#endif
