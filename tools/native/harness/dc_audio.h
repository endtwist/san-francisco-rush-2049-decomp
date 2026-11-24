/*
 * dc_audio.h -- audio heap blocks for the harness (dc-include: "dc_audio.h", dc-pre: dc_pi_requests_prepare();).
 *
 * pi_requests is the PI request list: an array of PiRequest {length, src, dst} that hw_dma_init takes from the heap (12 bytes each, two per DMA slot). The model
 * has no record type for the block (PiRequest is no heap record: the bytes are residue), so the state import leaves the pointer a token or a pointer into the
 * pad bytes the words fall in, and a store of a word through it lands in them in the host's byte order. A function that appends a request (hw_codebook_fetch, hw_sample_cache_resolve, hw_voice_build_sfd) gets a host array
 * here, decoded from the words of the case, registered in the address map as an array of 12-byte records (a "map" entry: a pointer to an entry maps back to the address of
 * its words, and the words stay with the model's members) and made the value of pi_requests; the entries the function wrote go back to their words after the call (dc_post_add).
 */
#ifndef DC_AUDIO_H
#define DC_AUDIO_H
#include <stdlib.h>
#include "native/nat_thunk.h"
#include "dc_thunk.h"

#define DC_PI_EXTRA 32u          /* entries past pi_request_count that the call may append */

static PiRequest *dc_pi_host_;
static u32 dc_pi_n64_, dc_pi_n_;

static void dc_pi_back_(void)
{
    u32 i;

    for (i = 0; i < dc_pi_n_; i++) {
        u32 a = dc_pi_n64_ + i * 12u;
        u32 w[3];

        w[0] = dc_pi_host_[i].length;
        w[1] = dc_pi_host_[i].src;
        w[2] = dc_pi_host_[i].dst;
        if (w[0] != nt_rd32(a)) nt_wr32(a, w[0]);
        if (w[1] != nt_rd32(a + 4)) nt_wr32(a + 4, w[1]);
        if (w[2] != nt_rd32(a + 8)) nt_wr32(a + 8, w[2]);
    }
}

static inline void dc_pi_requests_prepare(void)
{
    u32 i;

    if (pi_requests == NULL || pi_requests == NAT_PTR_NONE)
        return;
    dc_pi_n64_ = nat_map_n64(pi_requests);
    dc_pi_n_ = (u32)pi_request_count + DC_PI_EXTRA;
    dc_pi_host_ = (PiRequest *)calloc(dc_pi_n_, sizeof *dc_pi_host_);
    for (i = 0; i < dc_pi_n_; i++) {
        dc_pi_host_[i].length = nt_rd32(dc_pi_n64_ + i * 12u);
        dc_pi_host_[i].src = nt_rd32(dc_pi_n64_ + i * 12u + 4);
        dc_pi_host_[i].dst = nt_rd32(dc_pi_n64_ + i * 12u + 8);
    }
    nat_foreign_add(dc_pi_n64_, dc_pi_n_ * 12u, dc_pi_host_, dc_pi_n_ * (u32)sizeof *dc_pi_host_, 12u, (u32)sizeof *dc_pi_host_, "map");
    pi_requests = dc_pi_host_;
    dc_post_add(dc_pi_back_);
}

/* hw_dma_init makes the request list a host array and keeps the heap block it took (hw_dma_block) for hw_dma_exit: after the call the host array stands for the
 * block in the address map, so the word pi_requests exports as the block's address ("map" entry: the words stay with the model's members) */
extern u32 hw_dma_block;
static void dc_dma_map_(void)
{
    u32 n = (u32)hw.dma_slot_count * 2u;

    if (pi_requests != NULL && n != 0)
        nat_foreign_add(hw_dma_block, n * 12u, pi_requests, n * (u32)sizeof *pi_requests, 12u, (u32)sizeof *pi_requests, "map");
}
static inline void dc_dma_init_post(void) { dc_post_add(dc_dma_map_); }
#endif
