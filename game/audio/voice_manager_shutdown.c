/*
 * voice_manager_shutdown — shuts down the voice-entity manager.
 *
 * Runs only while the manager's running flag (snd_manager.running) is set. Frees the listener and voice manager buffers (voice_buffers_free),
 * posts the two shutdown commands (music stop and stop all), then waits until no slot of the sound command pool (snd_cmd_pool) is in use.
 * Only the audio thread ends that wait by freeing the two messages posted here, so the wait calls pp_spin() on each pass to let it run.
 * Afterwards clears the running flag, calls audio_shutdown and frees the source table (snd_sources.table), the priority tree nodes and the
 * event pool.
 *
 * ROM: 0x800C8918 (628 bytes)
 */
#include "native/types.h"
void pp_audio_shutdown(void);
void pp_snd_cmd_post_stop_all(void);
void pp_snd_cmd_post_music_stop(void);
void pp_heap_free_locked(void *payload);
void pp_voice_buffers_free(void);   /* audio/voice_buffers_free.c */

#define COMMAND_POOL_SLOTS 128

/* True when no block of the sound command pool is in use. */
static s32 command_pool_idle(void)
{
    s32 slot;

    for (slot = 0; slot < COMMAND_POOL_SLOTS; slot++) {
        if (snd_cmd_pool[slot].used)
            return 0;
    }
    return 1;
}

void voice_manager_shutdown(void)
{
    if (!snd_manager.running)
        return;
    pp_voice_buffers_free();
    pp_snd_cmd_post_music_stop();
    pp_snd_cmd_post_stop_all();
    while (!command_pool_idle())
        pp_spin();
    snd_manager.running = 0;
    pp_audio_shutdown();
    pp_heap_free_locked(snd_sources.table);
    pp_heap_free_locked(snd_priority_tree.nodes);
    pp_heap_free_locked(events.pool);
}
