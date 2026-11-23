/*
 * sndIsIdle — MusyX API: reports whether the engine is idle.
 *
 * Returns 1 if no hardware voice is active (up to
 * snd_voice_config.voice_count) and pp_hwGlobalActivity() reports none, or if the engine is not
 * running; otherwise 0. voice_alloc_lock.alloc_locked is set while the check runs.
 *
 * ROM: 0x800202C4 (172 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
s32 pp_hwGlobalActivity(void);
u8 pp_hwIsActive(s32 index);

u8 pp_sndIsIdle(void);

u8 pp_sndIsIdle(void)
{
    u8 active;
    s32 i;
    active = 0;
    if (snd_engine.initialized) {
        voice_alloc_lock.alloc_locked = 1;
        if (pp_hwGlobalActivity() == 0) {
            for (i = 0; i < snd_voice_config.voice_count; i++) {
                active = (u8)(active | (u8)pp_hwIsActive(i));
            }
        } else {
            active = 1;
        }
        voice_alloc_lock.alloc_locked = 0;
    }
    return (u8)(active == 0);
}
