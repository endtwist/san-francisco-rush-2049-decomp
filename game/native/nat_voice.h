/*
 * nat_voice.h -- the voice slot table and the request node pool (game/audio/voice_request_*.c): 24-byte slots in a heap block reached
 * through snd_voices.table, request nodes in a pool block reached through the free list (voice_req_free_list, typed head and tail) and the active list
 * (voice_req_active_list). A slot and a node are heap record objects (heap_800A4CB8_384, heap_800A4CB8_1536) made at their addresses,
 * the way nat_snd.h makes the sound nodes. The request units keep their own copies of the queueing and lookup code (as the originals do),
 * so each file's V3 evidence covers it; this header holds only the object accessors.
 */
#ifndef NAT_VOICE_H
#define NAT_VOICE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"

typedef heap_800A4CB8_1536 VoiceReq;    /* a voice request node */
typedef heap_800A4CB8_384 VoiceSlot;    /* a slot of the voice table */

#define VOICE_SLOT_N64_SIZE 24u
#define VOICE_REQ_N64_SIZE 32u

NAT_LIST_CHECK(VoiceReqFreeList, head, tail);
NAT_LIST_CHECK(voice_req_active_list_t, head, tail);

/* The slot of the voice table at `index` (0..255), whether or not the system was started with that many voices: the original reads the
 * neighbouring heap block past the count. NULL when there is no table. */
static inline heap_800A4CB8_384 *voice_slot_any(u32 index)
{
    if (snd_voices.table == NULL)
        return NULL;
    return (heap_800A4CB8_384 *)nat_obj_at(NAT_SID_heap_800A4CB8_384, nat_map_n64(snd_voices.table) + index * VOICE_SLOT_N64_SIZE);
}

/* The slot of the voice table at `index`, or NULL when there is no table or the index is beyond the voices the system was started with
 * (the original reads the neighbouring heap block there; a handle only ever carries an index below the count, and its low byte is the index, so 255 is the last). */
static inline heap_800A4CB8_384 *voice_slot(u32 index)
{
    if (index > 255 || index >= (u32)snd_voices_801460F4.count)
        return NULL;
    return voice_slot_any(index);
}

/* Node `index` of the request pool (the block voice_req.pool points at: 32-byte nodes). */
static inline heap_800A4CB8_1536 *voice_req_pool_node(u32 index)
{
    return (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req.pool) + index * VOICE_REQ_N64_SIZE);
}

/* The node at the back of the free list (the one the request units take), or NULL when the pool is used up (the original stores
 * through address 0 + offset there). */
static inline heap_800A4CB8_1536 *voice_req_free_back(void)
{
    return voice_req_free_list.tail;
}

/* The thunks' part: the active list's tail is a pointer member of a global block, which the state import leaves without a heap object;
 * make the tail and, with it, the chain of records it links back through. */
static inline void voice_req_active_prepare(void)
{
    if (voice_req_active_list.tail != NULL && nat_obj_n64(voice_req_active_list.tail) == 0)
        voice_req_active_list.tail = (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, nat_map_n64(voice_req_active_list.tail));
}

/* the request list operations (game/audio/voice_request_post.c, voice_req_find.c) */
void pp_voice_request_post(heap_800A4CB8_1536 *req);          /* files a request: retires the voice on a kind-2 request, queues the rest as active */
void voice_req_free_detach(heap_800A4CB8_1536 *node);         /* takes a node off the free list (the callers took it from the back) */
void voice_req_free_insert(heap_800A4CB8_1536 *node);         /* puts a node on the front of the free list */
void voice_req_release(heap_800A4CB8_1536 *node);             /* a request that is done: off the active list, onto the front of the free list */
heap_800A4CB8_1536 *pp_voice_req_find(const heap_800A4CB8_384 *key);   /* the newest active kind-3 request of the voice, or NULL */

#endif
