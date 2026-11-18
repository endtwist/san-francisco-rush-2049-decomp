/*
 * snd_reinit — MusyX: restarts the engine at a new rate.
 *
 * Like sndInit(), but uses hw_reinit() (no new AI thread) for the hardware
 * side before snd_init_engine().
 *
 * ROM: 0x800108E0 (160 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

s32 pp_snd_reinit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

s32 pp_snd_reinit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_frequency);
    {
        s32 result;
        ST(snd_engine.initialized, 0);
        if (voices <= 32)
            {
                ST(snd_engine.voice_count, voices);
            }
        else
            {
                ST(snd_engine.voice_count, 32);
            }
        ST(voice_pool.sequenced_limit, setting1);
        ST(voice_pool.external_limit, setting2);
        result = hw_reinit(_fp + 0, LD(snd_engine.voice_count), count, flags);
        if (result == 0)
            {
                result = snd_init_engine(pp_ld_u32(_fp + 0));
            }
        return result;
    }
}

PPRet pp_thunk_snd_reinit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_reinit(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u16)a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info_snd_reinit = { "snd_reinit", 0x800108E0u, "iiiiii", 'i', 32, pp_thunk_snd_reinit, 'g' };
