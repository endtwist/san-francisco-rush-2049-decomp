/*
 * voice_request_stop — queues a stop request for a voice from the voice table.
 *
 * Takes a voice handle (-1 is ignored). Its 24-byte entry sits in the table at
 * snd_voices.table, indexed by handle & 255; if the entry still holds that handle,
 * the function takes the head node of the free list (voice_req_free_list), marks it
 * kind 2 pointing at the entry, sets the entry's third flag byte, zeroes the
 * entry's handle and hands the node to voice_request_post.
 *
 * voice_request_post (static) either queues the node at the
 * tail of the active list (voice_req_active_list), or, for a kind-2 node whose entry's second flag byte
 * is clear, recycles instead: every node already on voice_req_active_list for the same
 * entry returns to voice_req_free_list, the entry's first flag byte and handle are
 * cleared, and the node itself returns to voice_req_free_list.
 *
 * ROM: 0x80095924 (184 bytes)  voice_request_stop
 * ROM: 0x800953CC  voice_request_post
 * Native: the voice entry and the request nodes are heap records (nat_voice.h); the entry of a handle is the slot of its low byte (a
 * handle whose index is not below the voice count names no entry and is ignored); an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"

void pp_voice_request_stop(s32 handle);

/* Queues a stop request for the voice `handle` names (-1 and a stale handle are ignored): the entry is flagged (its third flag byte set,
 * its handle cleared) and a kind-2 request for it is posted. */
void pp_voice_request_stop(s32 handle)
{
    heap_800A4CB8_384 *entry;
    heap_800A4CB8_1536 *node;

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
