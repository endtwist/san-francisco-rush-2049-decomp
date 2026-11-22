/*
 * sndIsIdle — MusyX API: reports whether the engine is idle.
 *
 * Returns 1 if no hardware voice is active (up to the voice count at
 * 0x8004FA18) and pp_hwGlobalActivity() reports none, or if the engine is not
 * running; otherwise 0. The flag 0x8004BE94 is set while the check runs.
 *
 * ROM: 0x800202C4 (172 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
s32 pp_hwGlobalActivity(void);
u8 pp_hwIsActive(s32 index);

u8 pp_sndIsIdle(void);

u8 pp_sndIsIdle(void)
{
    u8 active;
    s32 i;
    active = 0;
    if (snd_engine.initialized) {
        voice_pool_8004BE94.alloc_locked = 1;
        if (pp_hwGlobalActivity() == 0) {
            for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
                active = (u8)(active | (u8)pp_hwIsActive(i));
            }
        } else {
            active = 1;
        }
        voice_pool_8004BE94.alloc_locked = 0;
    }
    return (u8)(active == 0);
}

PPRet pp_thunk_sndIsIdle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndIsIdle();
    return r;
}
const PPPortInfo pp_info_sndIsIdle = { "sndIsIdle", 0x800202C4u, "", 'i', 8, pp_thunk_sndIsIdle, 'g' };
