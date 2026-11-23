/*
 * voice_request_post — files a voice request node (kind 2 retires the entry).
 *
 * A node of kind 2 whose entry has flag byte 1 clear first moves every active
 * node for the same entry from the active list (voice_req_active_list) to the free list
 * voice_req_free_list, clears the entry's flag byte 0 and handle, and puts itself on the
 * front of the free list. Any other node, and any kind-4 node, is put on the
 * front of the active list. The ROM takes the node in register s4 instead of
 * a0; list_remove and list_insert_before do the list work.
 *
 * Native: the request nodes link through next_link / prev_link (typed); the two lists, the active list and the free list, have typed head and tail
 * and are both doubly linked and direct, so the game's list routines (nat_list.h) work on them. voice_req_free_detach is the free list's removal
 * the other request units use.
 *
 * ROM: 0x800953CC (212 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"

typedef heap_800A4CB8_1536 VoiceReq;

#define FREE_LIST ((NatList *)&voice_req_free_list)
#define ACTIVE_LIST ((NatList *)&voice_req_active_list)

/* Takes a node off the free list (the callers took it from the list's back). */
void voice_req_free_detach(VoiceReq *node)
{
    pp_list_remove(FREE_LIST, node);
}

/* Puts a node on the front of the free list (voices_init builds the pool this way). */
void voice_req_free_insert(VoiceReq *node)
{
    pp_list_insert_before(FREE_LIST, node, voice_req_free_list.head);
}

/* A request that is done: off the active list, back on the front of the free list. */
void voice_req_release(VoiceReq *node)
{
    pp_list_remove(ACTIVE_LIST, node);
    pp_list_insert_before(FREE_LIST, node, voice_req_free_list.head);
}

/* Posts a voice request: a request of kind 2 for a voice that is not held cancels the queued requests for the same voice (they go back to
 * the free list), clears the voice and goes to the free list itself; every other request is queued as active. */
void pp_voice_request_post(VoiceReq *req)
{
    if (req->kind == 2) {
        heap_800A4CB8_384 *voice = req->key_s32;
        if (voice->hold == 0) {
            VoiceReq *node = voice_req_active_list.tail;
            while (node != NULL) {
                heap_800A4CB8_384 *node_voice = node->key_s32;
                VoiceReq *previous = node->prev_link;
                if (voice == node_voice)
                    voice_req_release(node);
                node = previous;
            }
            voice->in_use = 0;
            voice->handle = 0;
            voice_req_free_insert(req);
            return;
        }
    }
    pp_list_insert_before(ACTIVE_LIST, req, voice_req_active_list.head);
}
