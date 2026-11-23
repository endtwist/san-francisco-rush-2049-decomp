/*
 * voices_init — sets up the voice system for a number of voices.
 *
 * Initialises the request lists voice_req_active_list and the free list (both doubly
 * linked), stores the count in snd_voices_801460F4 and snd_voices_total, allocates and
 * clears the voice table (count entries of 24 bytes, snd_voices.table) and a pool of 3 * count 32-byte request nodes
 * (voice_req.pool) from the heap, and links every pool node into the free list. Also clears the five words of
 * voice_release_history and the stop-pending byte, and sets the voice-system-running byte.
 * The static helpers are list_init (set indirect/doubly bytes, then clear)
 * and list_head_clear (head, tail and count to 0).
 *
 * ROM: 0x800A4CB8 (408 bytes)
 */
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "native/nat_bounds.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);

void pp_voices_init(s32 count);

/* voices_init. The active request list is one record; the free list is the byte pair unk_80146138 /
 * unk_80146139 (indirect, doubly), the count word unk_8014613C and voice_req_free_list (head, tail). The voice table and the request pool are
 * heap blocks the game heap hands out (heap_alloc returns the payload address, the pool's word is voice_req.pool); the table's pointer is
 * snd_voices.table. The blocks are cleared slot by slot and node by node: a slot is a heap_800A4CB8_384 and a node a heap_800A4CB8_1536 made at its
 * place in the block (nat_voice.h). */
void pp_voices_init(s32 count)
{
    s32 i;
    s32 n;
    /* list_init(active list, indirect 0, doubly 1) */
    voice_req_active_list.indirect = 0;
    voice_req_active_list.doubly = 1;
    voice_req_active_list.head = NULL;
    voice_req_active_list.tail = NULL;
    voice_req_active_list.count = 0;
    snd_voices_801460F4.count = count;
    /* list_init(free list, indirect 0, doubly 1) */
    voice_req_free_list.indirect = 0;
    voice_req_free_list.doubly = 1;
    voice_req_free_list.head = NULL;
    voice_req_free_list.tail = NULL;
    voice_req_free_list.count = 0;
    snd_voices.table = (heap_800A4CB8_384 *)nat_map_host(pp_heap_alloc(NULL, (u32)snd_voices_801460F4.count * VOICE_SLOT_N64_SIZE));
    pp_heap_block_use_count_adjust(snd_voices.table, 0);
    if (count > 256)
        pp_fault("voices_init: more voices than a handle's index byte names", (u32)count);
    for (i = 0; i < count; i++)
        memset(voice_slot((u32)i), 0, sizeof *voice_slot((u32)i));
    n = count * 3;
    voice_req.pool = (heap_800A4CB8_1536 *)nat_obj_at(NAT_SID_heap_800A4CB8_1536, pp_heap_alloc(NULL, (u32)n * VOICE_REQ_N64_SIZE));
    pp_heap_block_use_count_adjust(voice_req.pool, 0);
    for (i = 0; i < n; i++) {
        heap_800A4CB8_1536 *node = voice_req_pool_node((u32)i);

        memset(node, 0, sizeof *node);
        voice_req_free_insert(node);
    }
    snd_voices_total = count;
    /* the number of voices released in each of the last five voices_update calls */
    for (i = 0; i < 5; i++)
        voice_release_history[i] = 0;
    /* a byte store at the top of the word: the other three bytes stay */
    snd_voices_80110288.stop_pending = (s32)((u32)snd_voices_80110288.stop_pending & 0x00FFFFFFu);
    snd_manager.voices_running = 1;
}
