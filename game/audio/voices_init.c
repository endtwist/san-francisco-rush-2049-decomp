/*
 * voices_init — sets up the voice system for a number of voices.
 *
 * Initialises the request lists 0x80146160 and 0x80146138 (both doubly
 * linked), stores the count at 0x801460F4 and 0x80144DB8, allocates and
 * clears the voice table (count entries of 24 bytes, pointer at
 * 0x80144C48) and a pool of 3 * count 32-byte request nodes (pointer at
 * 0x80146100) from the heap, and links every pool node into the free list
 * 0x80146138. Also clears five words at 0x801460C8 and the stop-pending
 * byte 0x8011028C, and sets the voice-system-running byte 0x80110284.
 * The static helpers are list_init (set indirect/doubly bytes, then clear)
 * and list_head_clear (ROM 0x800A370C: head, tail and count to 0).
 *
 * ROM: 0x800A4CB8 (408 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_voice.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);

void pp_voices_init(s32 count);

/* voices_init @ 0x800A4CB8. The active request list (0x80146160) is one record; the free list (0x80146138) is the byte pair unk_80146138 /
 * unk_80146139 (indirect, doubly), the count word unk_8014613C and voice_req_free_list (head, tail). The voice table and the request pool are
 * heap blocks the game heap hands out (heap_alloc, an address word); the table's word is the typed pointer snd_voices.table. */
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
    voice_req_free_list.head = 0;
    voice_req_free_list.tail = 0;
    voice_req_free_list.count = 0;
    snd_voices.table = (heap_800A4CB8_384 *)nat_map_host((u32)pp_heap_alloc(NULL, (s32)((u32)snd_voices_801460F4.count * 24u)));
    pp_heap_block_use_count_adjust(nat_map_n64(snd_voices.table), 0);
    rom_memset(nat_map_n64(snd_voices.table), 0, (u32)snd_voices_801460F4.count * 24u);
    n = count * 3;
    voice_req.pool = (u32)pp_heap_alloc(NULL, (s32)((u32)n * 32u));
    pp_heap_block_use_count_adjust(voice_req.pool, 0);
    rom_memset(voice_req.pool, 0, (u32)n * 32u);
    for (i = 0; i < n; i++)
        voice_req_free_insert(voice_req_node_at(voice_req.pool + (u32)i * 32u));
    snd_voices_total = count;
    /* the five words 0x801460C8 .. 0x801460D8: the number of voices released in each of the last five voices_update calls */
    for (i = 0; i < 5; i++)
        voice_release_history[i] = 0;
    /* a byte store at the top of the word: the other three bytes stay */
    snd_voices_80110288.stop_pending = (s32)((u32)snd_voices_80110288.stop_pending & 0x00FFFFFFu);
    snd_manager.voices_running = 1;
}

PPRet pp_thunk_voices_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voices_init = { "voices_init", 0x800A4CB8u, "i", 'v', 32, pp_thunk_voices_init, 'g' };
