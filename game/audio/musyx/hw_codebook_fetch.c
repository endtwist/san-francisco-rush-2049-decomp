/*
 * hw_codebook_fetch — MusyX hardware layer: returns the RDRAM copy of a
 * sample's ADPCM codebook.
 *
 * `id` is the codebook's ROM address (the word the sample directory holds: a SampleSource word of nl_samplebank.h, kept as the cache key and
 * as the source of the request, never read as a memory address). A cached node for it gets its countdown reset to 2 and its buffer is
 * returned. On a miss a node is taken from the free list (or, if that is empty, the first active node whose countdown is 0), moved to the
 * head of the active list, and a 12-byte request {0x100 bytes, ROM address, buffer} is appended to the PI DMA request list; the buffer is
 * returned straight away and is filled when the list runs (hw_dma_list_start).
 *
 * Native: the nodes are heap_8010FC80_1920 records linked by real pointers (active, freel), the request list is the PiRequest array recs
 * with nrec entries. The write-back hint of the data cache (dcache_create_dirty_range) is the original's call: under the harness it is the
 * recorded call, in the end state it is not made (native memory has no data cache); its result words (the running handle and counter that
 * hw_dma_list_reset set) stay state as the original keeps them.
 *
 * ROM: 0x80012234 (372 bytes)
 */
#include "pp_rt.h"
#include <stdlib.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"
#include "rom_calls.h"

u32 pp_hw_codebook_fetch(u32 id);

u32 pp_hw_codebook_fetch(u32 id)
{
    heap_8010FC80_1920 *head = active;
    heap_8010FC80_1920 *node;
    heap_8010FC80_1920 *fr;
    PiRequest *request;
    for (node = head; node != NULL; node = node->next) {
        if (node->id == id) {
            node->countdown = 2;
            return node->unk_8;
        }
    }
    fr = freel;
    if (fr != NULL) {
        heap_8010FC80_1920 *nx = fr->next;
        freel = nx;
        if (nx != NULL) {
            nx->unk_4 = NULL;
            head = active;
        }
        if (head != NULL) {
            head->unk_4 = fr;
            head = active;
        }
        fr->next = head;
        active = fr;
        node = fr;
    } else {
        node = head;
        while (node != NULL && node->countdown != 0)
            node = node->next;
    }
    node->countdown = 2;
    node->id = id;
    counter = counter + 0xC;
    NAT_CALL(handle = dcache_create_dirty_range(handle, counter), (void)0);
    request = &recs[nrec];
    request->src = id;
    request->length = 0x100;
    request->dst = node->unk_8;
    nrec = (u16)(nrec + 1);
    return node->unk_8;
}

/* The request list is the array the allocator gave hw_dma_init (`recs` points at its first entry): the diffcheck thunk reads the entries up to the one the call
 * writes out of the state into a host array, runs the function on it and writes the changed words back. In the end state recs is the array itself. */
PPRet pp_thunk_hw_codebook_fetch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    PiRequest *saved = recs;
    u32 base = recs != NULL ? nat_map_n64(recs) : 0;
    u32 words = 3u * ((u32)nrec + 1u);
    u32 *window = NULL;
    u32 *orig = NULL;
    u32 i;
    if (base != 0) {
        window = (u32 *)calloc(words, sizeof *window);
        orig = (u32 *)calloc(words, sizeof *orig);
        for (i = 0; i < words; i++)
            window[i] = orig[i] = nat_peek_u32(base + 4u * i);
        recs = (PiRequest *)window;
    }
    r.i = pp_hw_codebook_fetch(a[0].v.i);
    if (window != NULL) {
        recs = saved;
        for (i = 0; i < words; i++)
            if (window[i] != orig[i])
                nat_poke_u32(base + 4u * i, window[i]);
        free(window);
        free(orig);
    }
    return r;
}
const PPPortInfo pp_info_hw_codebook_fetch = { "hw_codebook_fetch", 0x80012234u, "i", 'i', 32, pp_thunk_hw_codebook_fetch, 'o' };
