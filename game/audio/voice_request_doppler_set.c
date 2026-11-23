/*
 * voice_request_doppler_set — sets the route field of a voice's request node.
 *
 * The handle (-1 means none) selects an entry of the voice table (snd_voices.table) by its low byte; nothing happens unless that entry still
 * holds the handle. If the active request list already has a kind-3 node for the entry, only its route is overwritten. Otherwise a node is taken
 * from the back of the free list, made a kind-3 request for the entry with route set to the argument and the value, stream and priority fields
 * set to -2.0f, and filed with voice_request_post. voice_request_volume_set, voice_request_pan_set and voice_request_surround_pan_set do the
 * same for the value, stream and priority fields.
 *
 * voice_request_post files a request node. A kind-2 node whose entry has its hold flag clear first moves every active node for the same entry to
 * the free list (voice_req_free_list), clears the entry's flags and handle, and puts itself on the front of the free list. Any other node, and
 * any kind-4 node, is put on the front of the active list (voice_req_active_list).
 *
 * voice_req_find returns an active node of kind 3 for the entry, or NULL.
 *
 * ROM: 0x8009570C (236 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * ROM: 0x800956BC (80 bytes)  voice_req_find
 *
 * An exhausted request pool drops the request: the original then stored through a null node, which no member of the model holds.
 */
#include "native/types.h"
#include "native/nat_voice.h"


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
