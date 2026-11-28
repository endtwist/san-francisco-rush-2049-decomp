/*
 * hw_sample_cache_resolve -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The first parameter is an AudioPieces inside a command of the voice command buffer. The model keeps those bytes as residue, so the generated entry
 * (a pointer to a record the model has no object for) would hand the function the pad bytes of the block, and the words it stores would reach the image
 * in the host's byte order. The entry decodes the three words of the record from the case (the two RAM addresses, then the two lengths as the halves of the
 * third word), passes the host record and writes the words the function changed back after the call.
 */
#include "../tools/native/harness/n64_thunk.h"
#include "dc_audio.h"

void hw_sample_cache_resolve(AudioPieces *out, u32 a1, u32 a2, u32 tag);

static AudioPieces dc_resolve_out_, dc_resolve_out0_;
static u32 dc_resolve_n64_;

static void dc_resolve_back_(void)
{
    u32 a = dc_resolve_n64_;

    if (dc_resolve_out_.ram[0] != dc_resolve_out0_.ram[0]) nt_wr32(a, dc_resolve_out_.ram[0]);
    if (dc_resolve_out_.ram[1] != dc_resolve_out0_.ram[1]) nt_wr32(a + 4, dc_resolve_out_.ram[1]);
    if (dc_resolve_out_.len[0] != dc_resolve_out0_.len[0] || dc_resolve_out_.len[1] != dc_resolve_out0_.len[1])
        nt_wr32(a + 8, (u32)dc_resolve_out_.len[0] << 16 | dc_resolve_out_.len[1]);
}

static PPRet dc_thunk_hw_sample_cache_resolve(const PPArg *a)
{
    PPRet r;
    u32 w;

    memset(&r, 0, sizeof r);
    dc_begin();
    dc_pi_requests_prepare();
    dc_resolve_n64_ = a[0].v.i;
    dc_resolve_out_.ram[0] = nt_rd32(dc_resolve_n64_);
    dc_resolve_out_.ram[1] = nt_rd32(dc_resolve_n64_ + 4);
    w = nt_rd32(dc_resolve_n64_ + 8);
    dc_resolve_out_.len[0] = (u16)(w >> 16);
    dc_resolve_out_.len[1] = (u16)w;
    dc_resolve_out0_ = dc_resolve_out_;
    dc_post_add(dc_resolve_back_);
    hw_sample_cache_resolve(&dc_resolve_out_, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    dc_end();
    return r;
}
const PPPortInfo dc_info_hw_sample_cache_resolve = { "hw_sample_cache_resolve", 0x80012730u, "iiii", 'v', 32, dc_thunk_hw_sample_cache_resolve, 'g' };
