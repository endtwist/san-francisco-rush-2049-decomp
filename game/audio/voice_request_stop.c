/*
 * voice_request_stop — queues a stop request for a voice from the voice table.
 *
 * Takes a voice handle (-1 is ignored). Its entry sits in snd_voices.table, indexed by the handle's low byte; if the entry still holds that
 * handle, the function takes the node at the back of the free list (voice_req_free_list), makes it a kind-2 request for the entry, sets the
 * entry's stopping flag, zeroes the entry's handle and hands the node to voice_request_post.
 *
 * ROM: 0x80095924 (184 bytes)  voice_request_stop
 * ROM: 0x800953CC  voice_request_post
 *
 * A handle whose index is not below the voice count names no entry and is ignored; an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "native/types.h"
#include "native/nat_voice.h"

void pp_voice_request_stop(s32 handle);

/* Queues a stop request for the voice `handle` names (-1 and a stale handle are ignored): the entry is flagged (its third flag byte set,
 * its handle cleared) and a kind-2 request for it is posted. */
void pp_voice_request_stop(s32 handle)
{
    VoiceSlot *entry;
    VoiceReq *node;

    if (handle == -1)
        return;
    entry = voice_slot((u32)(handle & 255));
    if (entry == NULL || entry->handle != handle)
        return;
    node = voice_req_free_back();
    if (node == NULL)
        return;
    node->busy = 0;
    voice_req_free_detach(node);
    node->kind = 2;
    node->key_s32 = entry;
    entry->stopping = 1;
    entry->handle = 0;
    pp_voice_request_post(node);
}
