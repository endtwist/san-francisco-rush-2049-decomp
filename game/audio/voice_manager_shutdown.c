/*
 * voice_manager_shutdown — shuts down the voice-entity manager.
 *
 * Runs only while the manager's running flag (0x8011023C) is set. Frees
 * the buffers at 0x8011025C and 0x80110260, posts two shutdown objects
 * (ROM 0x800C87F4 and 0x800C878C), then waits until no slot of the sound
 * command pool (0x80142DD8, 128 slots of 24 bytes) is in use (byte +3).
 * Only the audio thread ends that wait by freeing the two messages posted
 * here: the ROM busy-waits, restarting its pool scan at 0x800C8AA4, and
 * the port calls pp_spin() once per restart so the threaded game does not
 * spin forever. Afterwards clears the running flag, calls audio_shutdown
 * (ROM 0x800A4C54) and frees the tables at 0x80110244, 0x80110248 and
 * 0x80110270.
 *
 * ROM: 0x800C8918 (628 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_audio_shutdown(void);
void pp_snd_cmd_post_stop_all(void);
void pp_snd_cmd_post_music_stop(void);
void pp_heap_free_locked(u32 address);

void voice_manager_shutdown(void);

void voice_manager_shutdown(void)
{
    s32 slot;

    if (!snd_manager.running)
        return;
    if (snd_buffers.listener) {
        pp_heap_free_locked(nat_map_n64(snd_buffers.listener));
        snd_buffers.listener = 0;
    }
    if (snd_buffers.voice_manager) {
        pp_heap_free_locked(nat_map_n64(snd_buffers.voice_manager));
        snd_buffers.voice_manager = 0;
    }
    pp_snd_cmd_post_music_stop();
    pp_snd_cmd_post_stop_all();
    /* wait until the audio thread has consumed both messages: no slot of the command pool in use. The ROM restarts its scan from the first slot. */
    for (;;) {
        for (slot = 0; slot < 128 && !arr_80142DD8[slot].used; slot++)
            ;
        if (slot >= 128)
            break;
        pp_spin();
    }
    snd_manager.running = 0;
    pp_audio_shutdown();
    pp_heap_free_locked(snd_sources.table);
    pp_heap_free_locked(snd_priority_tree.nodes);
    pp_heap_free_locked(events.pool);
}

PPRet pp_thunk_voice_manager_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    voice_manager_shutdown();
    return r;
}
const PPPortInfo pp_info_voice_manager_shutdown = { "voice_manager_shutdown", 0x800C8918u, "", 'v', 32, pp_thunk_voice_manager_shutdown, 'g' };
