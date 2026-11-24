/*
 * nat_voice.h -- the voice slot table and the request node pool (game/audio/voice_request_*.c): 24-byte slots in a heap block reached
 * through snd_voices.table, request nodes in a pool block reached through the free list (voice_req_free_list, typed head and tail) and the active list
 * (voice_req_active_list). A slot and a node are heap record objects (VoiceSlot, VoiceReq) made at their addresses,
 * the way nat_snd.h makes the sound nodes. The request units keep their own copies of the queueing and lookup code (as the originals do),
 * so each file's V3 evidence covers it; this header holds only the object accessors.
 */
#ifndef NAT_VOICE_H
#define NAT_VOICE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"


#define VOICE_SLOT_N64_SIZE 24u
#define VOICE_REQ_N64_SIZE 32u

NAT_LIST_CHECK(VoiceReqFreeList, head, tail);
NAT_LIST_CHECK(voice_req_active_list_t, head, tail);

/* The slot of the voice table at `index` (0..255), whether or not the system was started with that many voices: the original reads the
 * neighbouring heap block past the count. NULL when there is no table. */
static inline VoiceSlot *voice_slot_any(u32 index)
{
    if (snd_voices.table == NULL)
        return NULL;
    return (VoiceSlot *)nat_obj_at(NAT_SID_VoiceSlot, nat_map_n64(snd_voices.table) + index * VOICE_SLOT_N64_SIZE);
}

/* The slot of the voice table at `index`, or NULL when there is no table or the index is beyond the voices the system was started with
 * (the original reads the neighbouring heap block there; a handle only ever carries an index below the count, and its low byte is the index, so 255 is the last). */
static inline VoiceSlot *voice_slot(u32 index)
{
    if (index > 255 || index >= (u32)snd_voice_slot_count.count)
        return NULL;
    return voice_slot_any(index);
}

/* Node `index` of the request pool (the block voice_req.pool points at: 32-byte nodes). */
static inline VoiceReq *voice_req_pool_node(u32 index)
{
    return (VoiceReq *)nat_obj_at(NAT_SID_VoiceReq, nat_map_n64(voice_req.pool) + index * VOICE_REQ_N64_SIZE);
}

/* The node at the back of the free list (the one the request units take), or NULL when the pool is used up (the original stores
 * through address 0 + offset there). */
static inline VoiceReq *voice_req_free_back(void)
{
    return voice_req_free_list.tail;
}

/* The thunks' part: the head and tail of a request list are pointer members of a global block, which the state import leaves without a heap
 * object (a token); make the nodes and, with them, the chain of records they link through. */
static inline void voice_req_node_prepare(VoiceReq **slot)
{
    if (*slot != NULL && nat_obj_n64(*slot) == 0)
        *slot = (VoiceReq *)nat_obj_at(NAT_SID_VoiceReq, nat_map_n64(*slot));
}

/* Both ends of the active list and of the free list, for the request units. */
static inline void voice_req_lists_prepare(void)
{
    voice_req_node_prepare(&voice_req_active_list.head);
    voice_req_node_prepare(&voice_req_active_list.tail);
    voice_req_node_prepare(&voice_req_free_list.head);
    voice_req_node_prepare(&voice_req_free_list.tail);
}

/* the request list operations (game/audio/voice_request_post.c, voice_req_find.c) */
void pp_voice_request_post(VoiceReq *req);          /* files a request: retires the voice on a kind-2 request, queues the rest as active */
void voice_req_free_detach(VoiceReq *node);         /* takes a node off the free list (the callers took it from the back) */
void voice_req_free_insert(VoiceReq *node);         /* puts a node on the front of the free list */
void voice_req_release(VoiceReq *node);             /* a request that is done: off the active list, onto the front of the free list */
VoiceReq *pp_voice_req_find(const VoiceSlot *key);   /* the newest active kind-3 request of the voice, or NULL */

#endif
