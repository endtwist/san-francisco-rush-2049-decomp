/*
 * voice_req_find — finds a voice request by key.
 *
 * Walks the voice-request list (voice_req_active_list) from its tail. Returns the first node whose kind is 3 and whose key equals the argument, or
 * NULL when none matches.
 *
 * ROM: 0x800956BC (80 bytes)
 */
#include "native/types.h"

VoiceReq *pp_voice_req_find(const VoiceSlot *key);

/* The newest active request (the list is walked from its tail) of kind 3 that belongs to the voice entry `key`, or NULL. */
VoiceReq *pp_voice_req_find(const VoiceSlot *key)
{
    VoiceReq *node;

    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}
