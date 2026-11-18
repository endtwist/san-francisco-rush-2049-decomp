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
#include "state.h"
#include "rom_calls.h"

void pp_voice_manager_shutdown(void);

void pp_voice_manager_shutdown(void)
{
    {
        u32 m;
        u32 end;
        if (LD(snd_manager.running))
            {
                if (LD(snd_buffers.listener))
                    {
                        heap_free_locked(LD(snd_buffers.listener));
                        ST(snd_buffers.listener, 0);
                    }
                if (LD(snd_buffers.voice_manager))
                    {
                        heap_free_locked(LD(snd_buffers.voice_manager));
                        ST(snd_buffers.voice_manager, 0);
                    }
                snd_cmd_post_music_stop();
                snd_cmd_post_stop_all();
                end = 0x801439D8u;
                do
                    {
                        m = 0x80142DD8u;
                        do
                            {
                                if (pp_ld_s8(m + 3 /*ShutdownMsg.used*/))
                                    {
                                        break;
                                    }
                                ({ u32 _o = m; m += 24u; _o; });
                            }
                        while (m != end);
                        if (m < end) pp_spin();   /* ROM 0x800C8AA4 restart: a slot still in use */
                    }
                while (m < end);
                ST(snd_manager.running, 0);
                audio_shutdown();
                heap_free_locked(LD(snd_sources.table));
                heap_free_locked(LD(snd_priority_tree.nodes));
                heap_free_locked(LD(g_events.pool));
            }
    }
}

PPRet pp_thunk_voice_manager_shutdown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voice_manager_shutdown();
    return r;
}
const PPPortInfo pp_info_voice_manager_shutdown = { "voice_manager_shutdown", 0x800C8918u, "", 'v', 32, pp_thunk_voice_manager_shutdown, 'g' };
