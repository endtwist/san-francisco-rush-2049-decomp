/*
 * voice_request_volume_set — sets the value field of a voice's request node.
 *
 * The handle (-1 means none) selects an entry of the voice table (snd_voices.table) by its low byte; nothing happens unless that entry still
 * holds the handle. If the active request list already has a kind-3 node for the entry (voice_req_find), only its value is overwritten.
 * Otherwise a node is taken from the back of the free list, made a kind-3 request for the entry with value set to the argument and the stream,
 * priority and route fields set to -2.0f, and filed with voice_request_post. voice_request_doppler_set, voice_request_pan_set and
 * voice_request_surround_pan_set do the same for the route, stream and priority fields.
 *
 * ROM: 0x80095BFC (236 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * ROM: 0x800956BC (80 bytes)  voice_req_find
 *
 * A handle whose index is not below the voice count names no entry and is ignored; an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "native/types.h"
#include "native/nat_voice.h"

void pp_voice_request_volume_set(s32 handle, f32 value);

/* Sets the volume (value) of the request for the voice `handle` names: the pending kind-3 request when there is one, else a new kind-3
 * request whose other three parameters are -2.0 (unchanged). */
void pp_voice_request_volume_set(s32 handle, f32 value)
{
    VoiceSlot *entry;
    VoiceReq *node;

    if (handle == -1)
        return;
    entry = voice_slot((u32)(handle & 255));
    if (entry == NULL || entry->handle != handle)
        return;
    node = pp_voice_req_find(entry);
    if (node != NULL) {
        node->value = value;
        return;
    }
    node = voice_req_free_back();
    if (node == NULL)
        return;
    node->busy = 0;
    voice_req_free_detach(node);
    node->kind = 3;
    node->stream = -2.0f;
    node->key_s32 = entry;
    node->priority = -2.0f;
    node->route = -2.0f;
    node->value = value;
    pp_voice_request_post(node);
}
