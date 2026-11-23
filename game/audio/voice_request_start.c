/*
 * voice_request_start — starts a voice request and returns its handle.
 *
 * Arguments: a resource id (-1 returns -1), a value and a stream float. It takes the first unused entry (in_use clear) of the voice table
 * (snd_voices.table), marks it in use, and gives it the handle (counter << 8) | index, where the handle counter counts from 1 and wraps at
 * 0xFFFFFF. With no free entry it returns -1. Otherwise it takes a node from the back of the free list (voice_req_free_list), makes it a kind-0
 * request for the entry with value and stream set from the arguments, files it with voice_request_post and returns the handle.
 *
 * ROM: 0x80095D04 (436 bytes)
 *
 * The handle carries the slot index in its low byte, so a table of more than 256 voices is not addressable (voice_slot refuses an index above
 * 255). With the node pool used up the call returns -1 before it takes an entry.
 *
 * dc-vary: 80110288=00FFFFFF; 80110288=00FFFFFE; 80110288=01000000   (the handle counter at its wrap point)
 * dc-keep: 801460F4-801460F7   (the voice count, 16 in every session: a perturbed count would read past the table)
 */
#include "native/types.h"
#include "native/nat_voice.h"

s32 pp_voice_request_start(s32 resource, f32 value, f32 stream);

/* Starts a request for the resource: takes the first unused voice entry, gives it a new handle and posts a kind-0 request carrying value
 * and stream. Returns the handle, or -1 for resource -1, no unused entry or no free request node. */
s32 pp_voice_request_start(s32 resource, f32 value, f32 stream)
{
    VoiceSlot *entry = NULL;
    VoiceReq *submission;
    u32 i;

    if (resource == -1)
        return -1;
    submission = voice_req_free_back();
    if (submission == NULL)
        return -1;
    for (i = 0;; i++) {
        VoiceSlot *slot = voice_slot(i);
        if (slot == NULL)
            break;
        if (slot->in_use == 0) {
            slot->fx_handle = (u32)-1;
            slot->in_use = 1;
            slot->hold = 0;
            slot->stopping = 0;
            slot->key_off_sent = 0;
            slot->stop_marked = 0;
            slot->deferred = 0;
            slot->handle = (s32)((voice_handle_state.handle_counter << 8) | i);
            if (voice_handle_state.handle_counter >= 16777215)
                voice_handle_state.handle_counter = 1;
            else
                voice_handle_state.handle_counter = voice_handle_state.handle_counter + 1;
            entry = slot;
            break;
        }
    }
    if (entry == NULL)
        return -1;
    submission->busy = 0;
    voice_req_free_detach(submission);
    submission->kind = 0;
    submission->key_s32 = entry;
    entry->resource = resource;
    submission->value = value;
    submission->stream = stream;
    pp_voice_request_post(submission);
    return entry->handle;
}
