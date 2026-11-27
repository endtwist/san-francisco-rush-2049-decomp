/*
 * voices_init — sets up the voice system for a number of voices.
 *
 * Initialises the request lists voice_req_active_list and voice_req_free_list (both doubly linked), stores the count in snd_voice_slot_count and
 * snd_voices_total, allocates and clears the voice table (count VoiceSlot entries, snd_voices.table) and a pool of 3 * count request nodes
 * (voice_req.pool) from the heap, and links every pool node into the free list. Also clears voice_release_history and the stop-pending flag, and
 * sets the voices-running flag.
 *
 * ROM: 0x800A4CB8 (408 bytes)
 */
#include "native/types.h"
#include "native/nat_voice.h"
#include "native/nat_heap_alloc.h"
void heap_block_use_count_adjust(void *payload, s32 decrement);

/* The voice table and the request pool are heap blocks the game heap hands out (heap_alloc returns the payload address); the table's
 * pointer is snd_voices.table, the pool's is voice_req.pool. Both blocks are cleared byte for byte, as the original's bzero of count * 24 and 3 * count * 32 bytes
 * clears the bytes no record member holds as well (nat_voice.h). */
/* the original's bzero of a block's first `bytes` bytes (0x80002790): every byte, the ones no member of the records holds among them */
static void payload_clear(void *payload, u32 bytes)
{
    static const u8 zero[256];
    u32 done;

    for (done = 0; done < bytes; done += sizeof zero) {
        u32 n = bytes - done < sizeof zero ? bytes - done : (u32)sizeof zero;
        nat_heap_write(nat_heap_place_at(payload, (s32)done), zero, n);
    }
}

void voices_init(s32 count)
{
    s32 i;
    s32 n;
    /* list_init(active list, indirect 0, doubly 1) */
    voice_req_active_list.indirect = 0;
    voice_req_active_list.doubly = 1;
    voice_req_active_list.head = NULL;
    voice_req_active_list.tail = NULL;
    voice_req_active_list.count = 0;
    snd_voice_slot_count.count = count;
    /* list_init(free list, indirect 0, doubly 1) */
    voice_req_free_list.indirect = 0;
    voice_req_free_list.doubly = 1;
    voice_req_free_list.head = NULL;
    voice_req_free_list.tail = NULL;
    voice_req_free_list.count = 0;
    snd_voices.table = nat_heap_alloc_records(NULL, NAT_SID_VoiceSlot, (u32)snd_voice_slot_count.count, VOICE_SLOT_N64_SIZE);
    heap_block_use_count_adjust(snd_voices.table, 0);
    if (count > 256)
        pp_fault("voices_init: more voices than a handle's index byte names", (u32)count);
    payload_clear(snd_voices.table, (u32)count * VOICE_SLOT_N64_SIZE);
    n = count * 3;
    voice_req.pool = (VoiceReq *)nat_heap_alloc_records(NULL, NAT_SID_VoiceReq, (u32)n, VOICE_REQ_N64_SIZE);   /* n records (the struct size is the whole block) */
    heap_block_use_count_adjust(voice_req.pool, 0);
    payload_clear(voice_req.pool, (u32)n * VOICE_REQ_N64_SIZE);
    for (i = 0; i < n; i++)
        voice_req_free_insert(voice_req_pool_node((u32)i));
    snd_voices_total = count;
    /* the number of voices released in each of the last five voices_update calls */
    for (i = 0; i < 5; i++)
        voice_release_history[i] = 0;
    /* the stop-pending flag is the top byte of the word; the other three bytes stay */
    voice_handle_state.stop_pending = (s32)((u32)voice_handle_state.stop_pending & 0x00FFFFFFu);
    snd_manager.voices_running = 1;
}
