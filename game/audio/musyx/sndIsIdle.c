/*
 * sndIsIdle — MusyX API: reports whether the engine is idle.
 *
 * Returns 1 if no hardware voice is active (up to the voice count at
 * 0x8004FA18) and hwGlobalActivity() reports none, or if the engine is not
 * running; otherwise 0. The flag 0x8004BE94 is set while the check runs.
 *
 * ROM: 0x800202C4 (172 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

u8 pp_sndIsIdle(void);

u8 pp_sndIsIdle(void)
{
    {
        u8 active;
        s32 i;
        active = 0;
        if (LD(snd_engine.initialized))
            {
                ST(voice_pool.alloc_locked, 1);
                if (hwGlobalActivity() == 0)
                    {
                        for (i = 0; i < LD(snd_engine.voice_count); i++)
                            {
                                active = (u8)(active | (u8)hwIsActive(i));
                            }
                    }
                else
                    {
                        active = 1;
                    }
                ST(voice_pool.alloc_locked, 0);
            }
        return (u8)(active == 0);
    }
}

PPRet pp_thunk_sndIsIdle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndIsIdle();
    return r;
}
const PPPortInfo pp_info_sndIsIdle = { "sndIsIdle", 0x800202C4u, "", 'i', 8, pp_thunk_sndIsIdle, 'g' };
