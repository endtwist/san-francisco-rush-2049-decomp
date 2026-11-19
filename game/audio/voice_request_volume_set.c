/*
 * voice_request_volume_set — sets the value field of a voice's request node.
 *
 * The handle (-1 means none) selects a 24-byte entry of the voice table at
 * *0x80144C48 by its low byte; nothing happens unless that entry still holds
 * the handle. If the active request list already has a kind-3 node for the
 * entry, only its value (+16) is overwritten. Otherwise a node is taken from
 * the back of the free list (the node at +12), made a kind-3 request for the
 * entry with value set to the argument and the stream (+20), priority (+24) and
 * route (+28) fields set to -2.0f, and filed with voice_request_post.
 * voice_request_doppler_set, voice_request_pan_set and voice_request_surround_pan_set do the same for
 * the route, stream and priority fields.
 *
 * voice_request_post (static copy) files a request node. A kind-2 node whose
 * entry has flag byte 1 clear first moves every active node for the same entry
 * to the free list 0x80146138, clears the entry's flag byte 0 and handle, and
 * puts itself on the front of the free list. Any other node, and any kind-4
 * node, is put on the front of the active list 0x80146160.
 *
 * voice_req_find returns an active node of kind 3 for the entry, or 0.
 *
 * ROM: 0x80095BFC (236 bytes)
 * ROM: 0x800953CC (212 bytes)  voice_request_post
 * ROM: 0x800956BC (80 bytes)  voice_req_find
 * Native: the voice entry and the request nodes are heap records (nat_voice.h); a handle whose index is not below the voice count names
 * no entry and is ignored; an exhausted node pool drops the request.
 *
 * dc-const: 801460F4=00000010   (the voice count, 16 in every session: the bound of the table index reads it; no session word held it for this call)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "rom_calls.h"

void pp_voice_request_volume_set(s32 handle, f32 value);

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

/* The newest active request (the list is walked from its tail) of kind 3 that belongs to the voice `key` (ROM 0x800956BC, a copy of
 * voice_req_find held in this file), or NULL. */
static heap_800A4CB8_1536 *find_request(const heap_800A4CB8_384 *key)
{
    heap_800A4CB8_1536 *node;
    for (node = voice_req_active_list.tail; node != NULL; node = node->prev_link) {
        if (node->key_s32 == key && node->kind == 3)
            return node;
    }
    return NULL;
}

/* Sets the volume (value) of the request for the voice `handle` names: the pending kind-3 request when there is one, else a new kind-3
 * request whose other three parameters are -2.0 (unchanged). */
void pp_voice_request_volume_set(s32 handle, f32 value)
{
    heap_800A4CB8_384 *entry;
    heap_800A4CB8_1536 *node;

    if (handle == -1)
        return;
    entry = voice_slot((u32)(handle & 255));
    if (entry == NULL || entry->handle != handle)
        return;
    node = find_request(entry);
    if (node != NULL) {
        node->value = value;
        return;
    }
    node = voice_req_free_back();
    if (node == NULL)
        return;
    node->busy = 0;
    list_remove(0x80146138u, nat_map_n64(node));
    node->kind = 3;
    node->stream = -2.0f;
    node->key_s32 = entry;
    node->priority = -2.0f;
    node->route = -2.0f;
    node->value = value;
    post_request(node);
}

PPRet pp_thunk_voice_request_volume_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    voice_req_active_prepare();
    pp_voice_request_volume_set((s32)a[0].v.i, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_voice_request_volume_set = { "voice_request_volume_set", 0x80095BFCu, "if", 'v', 32, pp_thunk_voice_request_volume_set, 'g' };
