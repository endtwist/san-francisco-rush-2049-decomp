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
 * Native: the voice entry and the request nodes are heap records (nat_voice.h); the value arrives as float bits and is a float here (the
 * thunk turns the word into it); a handle whose index is not below the voice count names no entry and is ignored; an exhausted node pool
 * drops the request. voice_req_find and voice_request_post are called through the registry (voice_request_post takes its node in register
 * s4 in the ROM, which the registry entry hides).
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_voice.h"
#include "rom_calls.h"
#undef voice_req_find       /* the native functions are called directly */
#undef voice_request_post

void pp_voice_request_pan_set(s32 handle, f32 pan);

/* Sets the stream (pan) of the request for the voice `handle` names: the pending kind-3 request when there is one, else a new kind-3
 * request whose other three parameters are -2.0 (unchanged), posted. */
void pp_voice_request_pan_set(s32 handle, f32 pan)
{
    heap_800A4CB8_384 *entry;
    heap_800A4CB8_1536 *node;

    if (handle == -1)
        return;
    entry = voice_slot((u32)(handle & 0xFF));
    if (entry == NULL || entry->handle != handle)
        return;
    node = voice_req_find(entry);
    if (node != NULL) {
        node->stream = pan;
        return;
    }
    node = voice_req_free_back();
    if (node == NULL)
        return;
    node->busy = 0;
    voice_req_free_detach(node);
    node->kind = 3;
    node->value = -2.0f;
    node->key_s32 = entry;
    node->priority = -2.0f;
    node->route = -2.0f;
    node->stream = pan;
    pp_voice_request_post(node);
}

PPRet pp_thunk_voice_request_pan_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_voice_request_pan_set((s32)a[0].v.i, nat_bits_f32(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_voice_request_pan_set = { "voice_request_pan_set", 0x80095B10u, "ii", 'v', 32, pp_thunk_voice_request_pan_set, 'o' };
