/*
 * voice_request_post — files a voice request node (kind 2 retires the entry).
 *
 * A node of kind 2 whose entry has flag byte 1 clear first moves every active
 * node for the same entry from the active list 0x80146160 to the free list
 * 0x80146138, clears the entry's flag byte 0 and handle, and puts itself on the
 * front of the free list. Any other node, and any kind-4 node, is put on the
 * front of the active list. The ROM takes the node in register s4 instead of
 * a0; list_remove and list_insert_before do the list work.
 *
 * ROM: 0x800953CC (212 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_voice_request_post(heap_800A4CB8_1536 *req);

/* Posts a voice request: a request of kind 2 for a voice that is not held cancels the queued requests for the same voice (they go back to
 * the free list), clears the voice and goes to the free list itself; every other request is queued as active. The lists are the game's
 * generic lists (list_remove / list_insert_before take the list and the record by address). */
void pp_voice_request_post(heap_800A4CB8_1536 *req)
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

PPRet pp_thunk_voice_request_post(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the request records are heap objects the state import has not made behind the list's tail: make the tail and the chain behind it */
    if (voice_req_active_list.tail != NULL && nat_obj_n64(voice_req_active_list.tail) == 0)
        voice_req_active_list.tail = (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req_active_list.tail));
    pp_voice_request_post((heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voice_request_post = { "voice_request_post", 0x800953CCu, "i", 'v', 32, pp_thunk_voice_request_post, 'o' };
