/*
 * voice_request_surround_pan_set — queues an update of a voice's third parameter (the surround pan).
 *
 * `handle` selects an entry (its low byte) of the voice table snd_voices.table; it is used only if the entry's handle matches. If a pending
 * request of kind 3 already exists for the entry (the pending list is voice_req_active_list) only its priority field is overwritten with
 * `value`. Otherwise a request node is taken from the free list (voice_req_free_list), set to kind 3 with the other three fields at -2.0
 * ("unchanged") and the value in priority, and queued by voice_request_post. Callers pass the sound's third float parameter (default 0.0,
 * clamped to -1..1 in snd_start_cmd).
 *
 * ROM: 0x80095A24 (236 bytes)
 *
 * A handle whose index is not below the voice count names no entry and is ignored; an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "native/types.h"
#include "native/nat_voice.h"

void pp_voice_request_surround_pan_set(s32 handle, f32 value);

/* Sets the third parameter (priority) of the request for the voice `handle` names: the pending kind-3 request when there is one, else a
 * new kind-3 request whose other three parameters are -2.0 (unchanged). */
void pp_voice_request_surround_pan_set(s32 handle, f32 value)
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
        node->priority = value;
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
    node->stream = -2.0f;
    node->route = -2.0f;
    node->priority = value;
    pp_voice_request_post(node);
}
