/*
 * voices_shutdown — stops all voices and frees the voice tables.
 *
 * Calls voices_stop_all, then waits until the audio thread has cleared the
 * stop-pending byte 0x8011028C and emptied the request list at 0x80146160
 * (the ROM spins on both; the port calls pp_spin() so the other thread
 * can run). Then clears the running byte 0x80110284 and frees the voice
 * table (*0x80144C48) and the request node pool (*0x80146100), each under
 * the heap lock 0x80152770: take the lock, heap_free (ROM 0x80095FD8),
 * release the lock.
 *
 * ROM: 0x800A4B6C (232 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

static void pp_heap_lock_take(void);
static void pp_heap_lock_release(void);
static void pp_heap_free_with_lock(u32 address);
void pp_voices_shutdown(void);

static
void pp_heap_lock_take(void)
{
    {
        rom_osRecvMesg(0x80152770u, 0, 1);
    }
}

static
void pp_heap_lock_release(void)
{
    {
        rom_osSendMesg(0x80152770u, 0, 0);
    }
}

static
void pp_heap_free_with_lock(u32 address)
{
    {
        pp_heap_lock_take();
        heap_free(address, 0);
        pp_heap_lock_release();
    }
}

void pp_voices_shutdown(void)
{
    {
        voices_stop_all();
        while (pp_ld_s8(0x8011028Cu) != 0)
            {
                pp_spin();   /* ROM: lb / bnel self on 0x8011028C, cleared by another thread */
            }
        while (LD(voice_req_active_list.head) != 0)
            {
                pp_spin();   /* ROM: lw / bnel self on the list head, emptied by another thread */
            }
        ST(snd_manager.voices_running, 0);
        pp_heap_free_with_lock(LD(snd_voices.table));
        pp_heap_free_with_lock(LD(voice_req.pool));
    }
}

PPRet pp_thunk_voices_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voices_shutdown();
    return r;
}
const PPPortInfo pp_info_voices_shutdown = { "voices_shutdown", 0x800A4B6Cu, "", 'v', 32, pp_thunk_voices_shutdown, 'g' };
