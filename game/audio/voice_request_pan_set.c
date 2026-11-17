/*
 * voice_request_pan_set — sets the stream field of a voice's request node.
 *
 * Arguments: a handle (-1 means none) and the new value as raw float bits. The
 * handle's low byte selects a 24-byte entry of the voice table at *0x80144C48;
 * nothing happens unless the entry still holds the handle. If a live kind-3
 * request node exists for the entry (voice_req_find) its stream field (+0x14)
 * is overwritten; otherwise a node is taken from the back of the free list
 * 0x80146138, made a kind-3 request with the stream field set to the value and
 * the other three float fields (+0x10, +0x18, +0x1C) set to -2.0f, and filed
 * with voice_request_post. voice_request_volume_set, voice_request_doppler_set and
 * voice_request_surround_pan_set do the same for the other fields.
 *
 * ROM: 0x80095B10 (236 bytes)
 */
#include "pp_rt.h"

void pp_voice_request_pan_set(s32 handle, u32 value_bits)
{
    u32 idx, rec, v, node;
    if (handle == -1)
        return;
    idx = (u32)(handle & 0xFF) * 24u;
    rec = pp_ld_u32(0x80144C48u) + idx;
    if (pp_ld_s32(rec + 8) != handle)
        return;
    v = pp_call_i(0x800956BCu, "i", "voice_req_find", 1, pp_ai(rec));
    if (v != 0) {
        pp_st_u32(v + 0x14, value_bits);
        return;
    }
    node = pp_ld_u32(0x80146138u + 0xC);
    pp_st_u8(node + 9, 0);
    pp_call_i(0x8009211Cu, "ii", "list_remove", 2, pp_ai(0x80146138u), pp_ai(node));
    pp_st_u8(node + 8, 3);
    pp_st_u32(node + 0x10, 0xC0000000u);                       /* -2.0f */
    pp_st_u32(node + 0xC, idx + pp_ld_u32(0x80144C48u));
    pp_st_u32(node + 0x18, 0xC0000000u);
    pp_st_u32(node + 0x1C, 0xC0000000u);
    pp_st_u32(node + 0x14, value_bits);
    /* voice_request_post is IPA: its parameter is s4 (ipa_maps.txt "800953CC s4") */
    pp_call_v(0x800953CCu, "i", "voice_request_post", 1, pp_ai(node));
}

PPRet pp_thunk_voice_request_pan_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_voice_request_pan_set((s32)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_voice_request_pan_set = { "voice_request_pan_set", 0x80095B10u, "ii", 'v', 32, pp_thunk_voice_request_pan_set, 'o' };
