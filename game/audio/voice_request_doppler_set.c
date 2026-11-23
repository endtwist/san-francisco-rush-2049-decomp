/*
 * voice_request_doppler_set — sets the route field of a voice's request node.
 *
 * The handle (-1 means none) selects a 24-byte entry of the voice table at
 * snd_voices.table by its low byte; nothing happens unless that entry still holds
 * the handle. If the active request list already has a kind-3 node for the
 * entry, only its route (+28) is overwritten. Otherwise a node is taken from
 * the back of the free list (the node at +12), made a kind-3 request for the
 * entry with route set to the argument and the value (+16), stream (+20) and
 * priority (+24) fields set to -2.0f, and filed with voice_request_post.
 * voice_request_volume_set, voice_request_pan_set and voice_request_surround_pan_set do the same
 * for the value, stream and priority fields.
 *
 * voice_request_post files a request node. A kind-2 node whose
 * entry has flag byte 1 clear first moves every active node for the same entry
 * to the free list (voice_req_free_list), clears the entry's flag byte 0 and handle, and
 * puts itself on the front of the free list. Any other node, and any kind-4
 * node, is put on the front of the active list (voice_req_active_list).
 *
 * voice_req_find returns an active node of kind 3 for the entry, or 0.
 *
 * ROM: 0x8009570C (236 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * ROM: 0x800956BC (80 bytes)  voice_req_find
 * Native: the voice table is an array of 24-byte voice records (the record at slot i is made at the table address + 24 * i, as nat_snd.h
 * does for the sound nodes); the request nodes are heap records linked through typed pointers, the tail of the free list is a request node. An exhausted request pool drops the request: the original then stored through address 0
 * (a store no native member holds) and the list calls ignored the null node, so no word of the model differs.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"

typedef heap_800A4CB8_1536 VoiceReq;
typedef heap_800A4CB8_384 VoiceSlot;

#define VOICE_SLOTS 256u            /* the handle's low byte selects the slot */

void pp_voice_request_doppler_set(s32 handle, f32 value);

/* Sets the doppler (route) field of the kind-3 request of the voice that `handle` names, queueing a new request when it has none. */
void pp_voice_request_doppler_set(s32 handle, f32 value)
{
    VoiceSlot *voice;
    VoiceReq *req;

    if (handle == -1)
        return;
    voice = voice_slot_any((u32)handle & (VOICE_SLOTS - 1u));
    if (voice == NULL || handle != voice->handle)
        return;
    req = pp_voice_req_find(voice);
    if (req != NULL) {
        req->route = value;
        return;
    }
    req = voice_req_free_back();
    if (req == NULL)
        return;
    req->busy = 0;
    voice_req_free_detach(req);
    req->kind = 3;
    req->value = -2.0f;
    req->key_s32 = voice;
    req->stream = -2.0f;
    req->priority = -2.0f;
    req->route = value;
    pp_voice_request_post(req);
}
