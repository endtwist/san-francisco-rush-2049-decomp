/*
 * nat_voice.h -- the voice slot table and the request node pool (game/audio/voice_request_*.c): 24-byte slots in a heap block reached
 * through snd_voices.table, request nodes in a pool block reached through the free list (voice_req_free_list, typed head and tail) and the active list
 * (voice_req_active_list). The slots and the nodes are the record arrays of their heap blocks
 * (nat_heap_alloc_records, heap_alloc_record). The request units keep their own copies of the queueing and lookup code (as the originals do),
 * so each file's V3 evidence covers it; this header holds only the object accessors.
 */
#ifndef NAT_VOICE_H
#define NAT_VOICE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"
#include "native/nat_heap.h"
#include "native/nat_table.h"


#define VOICE_SLOT_N64_SIZE 24u
#define VOICE_SLOT_HANDLE_OFFSET 8u   /* VoiceSlot.handle */
#define VOICE_REQ_N64_SIZE 32u

NAT_LIST_CHECK(VoiceReqFreeList, head, tail);
NAT_LIST_CHECK(voice_req_active_list_t, head, tail);

/* The handle word of slot `index` (0..255) of the voice table as the original reads it, whether or not the system was started with that many voices: the
 * slot's handle, else the word at that place past the table (the bytes of the heap that follow it, nat_heap_read). -1 when there is no table. */
static inline s32 voice_slot_handle_any(u32 index)
{
    u8 b[4];

    if (snd_voices.table == NULL)
        return -1;
    if (index < (u32)snd_voice_slot_count.count)
        return snd_voices.table[index].handle;
    nat_heap_read(nat_heap_arena_place(snd_voices.table) + index * VOICE_SLOT_N64_SIZE + VOICE_SLOT_HANDLE_OFFSET, b, 4);
    return (s32)((u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]);
}

/* The members of slot `index` of the voice table as the original reads them whether or not the system was started with that many voices: the slot's
 * members, else the bytes at that place past the table (the heap that follows it, as voice_slot_handle_any reads the handle). *hold is the hold byte (N64
 * +1), *fx_handle the effect handle word (+16). 0 when there is no table. */
#define VOICE_SLOT_HOLD_OFFSET 1u
#define VOICE_SLOT_FX_OFFSET 16u
static inline int voice_slot_read_any(u32 index, s8 *hold, u32 *fx_handle)
{
    u8 b[VOICE_SLOT_N64_SIZE];

    if (snd_voices.table == NULL)
        return 0;
    if (index < (u32)snd_voice_slot_count.count) {
        *hold = snd_voices.table[index].hold;
        *fx_handle = snd_voices.table[index].fx_handle;
        return 1;
    }
    nat_heap_read(nat_heap_arena_place(snd_voices.table) + index * VOICE_SLOT_N64_SIZE, b, VOICE_SLOT_N64_SIZE);
    *hold = (s8)b[VOICE_SLOT_HOLD_OFFSET];
    *fx_handle = (u32)b[VOICE_SLOT_FX_OFFSET] << 24 | (u32)b[VOICE_SLOT_FX_OFFSET + 1] << 16 | (u32)b[VOICE_SLOT_FX_OFFSET + 2] << 8 | b[VOICE_SLOT_FX_OFFSET + 3];
    return 1;
}

/* The slot of the voice table at `index` (0..255), NULL when there is no table. A slot past the voice count is the record over the heap bytes at that
 * place past the table (nat_table.h: the view of a VoiceSlot there, the same record on every later call): the original indexes the table by the
 * handle's low byte with no bound, and goes on with those bytes when their handle word equals the handle it looks for (voice_slot_handle_any). */
static inline VoiceSlot *voice_slot_any(u32 index)
{
    if (snd_voices.table == NULL)
        return NULL;
    if (index >= (u32)snd_voice_slot_count.count)
        return NAT_TABLE_RECORD(VoiceSlot, snd_voices.table, index, VOICE_SLOT_N64_SIZE);
    return &snd_voices.table[index];
}

/* The slot of the voice table at `index`, or NULL when there is no table or the index is beyond the voices the system was started with
 * (a handle only ever carries an index below the count, and its low byte is the index, so 255 is the last). */
static inline VoiceSlot *voice_slot(u32 index)
{
    if (index > 255 || index >= (u32)snd_voice_slot_count.count)
        return NULL;
    return voice_slot_any(index);
}

/* Node `index` of the request pool (the record array of the block voice_req.pool points at: 32-byte nodes). */
static inline VoiceReq *voice_req_pool_node(u32 index)
{
    return &voice_req.pool[index];
}

/* The node at the back of the free list (the one the request units take), or NULL when the pool is used up (the original stores
 * through address 0 + offset there). */
static inline VoiceReq *voice_req_free_back(void)
{
    return voice_req_free_list.tail;
}

/* the request list operations (game/audio/voice_request_post.c, voice_req_find.c) */
void voice_request_post(VoiceReq *req);          /* files a request: retires the voice on a kind-2 request, queues the rest as active */
void voice_req_free_detach(VoiceReq *node);         /* takes a node off the free list (the callers took it from the back) */
void voice_req_free_insert(VoiceReq *node);         /* puts a node on the front of the free list */
void voice_req_release(VoiceReq *node);             /* a request that is done: off the active list, onto the front of the free list */
VoiceReq *voice_req_find(const VoiceSlot *key);   /* the newest active kind-3 request of the voice, or NULL */

#endif
