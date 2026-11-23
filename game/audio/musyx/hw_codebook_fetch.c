/*
 * hw_codebook_fetch — MusyX hardware layer: returns the cached copy of a
 * sample's ADPCM codebook.
 *
 * `id` is the codebook's ROM address (the word the sample directory holds: a SampleSource word of nl_samplebank.h, kept as the cache key and
 * as the source of the request, never read as a memory address). A cached node for it gets its countdown reset to 2 and its buffer is
 * returned. On a miss a node is taken from the free list (or, if that is empty, the first active node whose countdown is 0), moved to the
 * head of the active list, and a 12-byte request {0x100 bytes, ROM address, buffer} is appended to the PI DMA request list; the buffer is
 * returned straight away and is filled when the list runs (hw_dma_list_start).
 *
 * Native: the nodes are CodebookNode records linked by real pointers (codebook_active, codebook_free), the request list is the PiRequest array pi_requests
 * with pi_request_count entries. The write-back hint of the data cache (dcache_create_dirty_range) is the original's call: under the harness it is the
 * recorded call, in the end state it is not made (native memory has no data cache); its result words (the running handle and counter that
 * hw_dma_list_reset set) stay state as the original keeps them.
 *
 * ROM: 0x80012234 (372 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_audio_types.h"
#include "native/nat_stage.h"

u32 pp_hw_codebook_fetch(u32 id);

u32 pp_hw_codebook_fetch(u32 id)
{
    CodebookNode *head = codebook_active;
    CodebookNode *node;
    CodebookNode *fr;
    PiRequest *request;
    for (node = head; node != NULL; node = node->next) {
        if (node->id == id) {
            node->countdown = 2;
            return node->buffer;
        }
    }
    fr = codebook_free;
    if (fr != NULL) {
        CodebookNode *nx = fr->next;
        codebook_free = nx;
        if (nx != NULL) {
            nx->previous = NULL;
            head = codebook_active;
        }
        if (head != NULL) {
            head->previous = fr;
            head = codebook_active;
        }
        fr->next = head;
        codebook_active = fr;
        node = fr;
    } else {
        node = head;
        while (node != NULL && node->countdown != 0)
            node = node->next;
    }
    node->countdown = 2;
    node->id = id;
    dcache_hint_counter = dcache_hint_counter + 0xC;
    request = &pi_requests[pi_request_count];
    request->src = id;
    request->length = 0x100;
    request->dst = node->buffer;
    pi_request_count = (u16)(pi_request_count + 1);
    return node->buffer;
}
