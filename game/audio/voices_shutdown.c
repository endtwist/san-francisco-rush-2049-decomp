/*
 * voices_shutdown — stops all voices and frees the voice tables.
 *
 * Calls voices_stop_all, then waits until the audio thread has cleared the stop-pending byte and emptied the request list (the ROM spins on
 * both; pp_spin() lets the other thread run). Then clears the voices-running byte and frees the voice table and the request node pool, each
 * under the heap lock (take the lock, heap_free, release it).
 *
 * ROM: 0x800A4B6C (232 bytes)
 * Native: the voice table is a typed pointer; the request pool is the heap block whose payload address the model keeps in voice_req.pool
 * (the allocator's word, mapped back with nat_map_host).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
void pp_voices_stop_all(void);
void heap_free(void *payload, s32 tag);

void pp_voices_shutdown(void);

/* frees a heap block (its payload) with the heap lock held */
static void heap_free_with_lock(void *payload)
{
    nat_heap_lock_take();
    heap_free(payload, 0);
    nat_heap_lock_give();
}

void pp_voices_shutdown(void)
{
    pp_voices_stop_all();
    /* the stop-pending flag is the byte at N64 +0 of the word snd_voices_80110288.stop_pending (its top byte) */
    while ((s8)((u32)snd_voices_80110288.stop_pending >> 24) != 0)
        pp_spin();
    while (voice_req_active_list.head != NULL)
        pp_spin();
    snd_manager.voices_running = 0;
    heap_free_with_lock(snd_voices.table);
    heap_free_with_lock(nat_map_host(voice_req.pool));
}

PPRet pp_thunk_voices_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_shutdown();
    return r;
}
const PPPortInfo pp_info_voices_shutdown = { "voices_shutdown", 0x800A4B6Cu, "", 'v', 32, pp_thunk_voices_shutdown, 'g' };
