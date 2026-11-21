/*
 * voice_request_stop — queues a stop request for a voice from the voice table.
 *
 * Takes a voice handle (-1 is ignored). Its 24-byte entry sits in the table at
 * *0x80144C48, indexed by handle & 255; if the entry still holds that handle,
 * the function takes the head node of the node list 0x80146138, marks it
 * kind 2 pointing at the entry, sets the entry's third flag byte, zeroes the
 * entry's handle and hands the node to voice_request_post.
 *
 * voice_request_post (static, ROM 0x800953CC) either queues the node at the
 * tail of list 0x80146160, or, for a kind-2 node whose entry's second flag byte
 * is clear, recycles instead: every node already on 0x80146160 for the same
 * entry returns to 0x80146138, the entry's first flag byte and handle are
 * cleared, and the node itself returns to 0x80146138.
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

/* Queues a voice request (ROM 0x800953CC, a copy of voice_request_post held in this file): a request of kind 2 for a voice that is not held
 * cancels the requests queued for the same voice (they go back to the free list), clears the voice and goes to the free list itself; every
 * other request is queued as active. The lists are the game's generic lists (list_remove / list_insert_before take the list and the record
 * by address). */
static void post_request(heap_800A4CB8_1536 *req)
{
    const u32 active = 0x80146160u, freel = 0x80146138u;
    if (req->kind == 2) {
        heap_800A4CB8_384 *voice = req->key_s32;
        if (voice->hold == 0) {
            heap_800A4CB8_1536 *node = voice_req_active_list.tail;
            while (node != NULL) {
                heap_800A4CB8_384 *node_voice = node->key_s32;
                heap_800A4CB8_1536 *previous = node->prev_link;
                if (voice == node_voice) {
                    list_remove(active, nat_map_n64(node));
                    list_insert_before(freel, nat_map_n64(node), voice_req_free_list.head);
                    voice = req->key_s32;
                }
                node = previous;
            }
            voice->in_use = 0;
            voice->handle = 0;
            list_insert_before(freel, nat_map_n64(req), voice_req_free_list.head);
            return;
        }
    }
    list_insert_before(active, nat_map_n64(req), nat_map_n64(voice_req_active_list.head));
}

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
    list_remove(0x80146138u, nat_map_n64(node));
    node->kind = 2;
    node->key_s32 = entry;
    entry->stopping = 1;
    entry->handle = 0;
    post_request(node);
}

PPRet pp_thunk_voice_request_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    voice_req_active_prepare();
    pp_voice_request_stop((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voice_request_stop = { "voice_request_stop", 0x80095924u, "i", 'v', 32, pp_thunk_voice_request_stop, 'g' };
