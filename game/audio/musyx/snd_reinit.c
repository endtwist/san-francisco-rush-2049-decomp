/*
 * snd_reinit — MusyX: restarts the engine at a new rate.
 *
 * Like sndInit(), but uses hw_reinit() (no new AI thread) for the hardware
 * side before pp_snd_init_engine().
 *
 * ROM: 0x800108E0 (160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "../nat_frame.h"
#include "rom_calls.h"
s32 pp_snd_init_engine(u32 frequency);
s32 pp_hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags);

s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

/* Reconfigures the sound engine: the voice count (at most 32), the limits for sequenced and external voices, then the hardware layer
 * (the frequency goes through a stack slot the callees read and update) and, when that succeeds, the engine itself. */
s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
{
    u32 *slot = NAT_FRAME_SLOT(8, 0);
    s32 result;
    *slot = frequency;
    snd_engine.initialized = 0;
    if (voices <= 32)
        snd_engine_8004FA18.voice_count = voices;
    else
        snd_engine_8004FA18.voice_count = 32;
    voice_pool.sequenced_limit = setting1;
    voice_pool.external_limit = setting2;
    result = pp_hw_reinit(slot, snd_engine_8004FA18.voice_count, count, flags);
    if (result == 0)
        result = pp_snd_init_engine(*slot);
    return result;
}

PPRet pp_thunk_snd_reinit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_reinit(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u16)a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info_snd_reinit = { "snd_reinit", 0x800108E0u, "iiiiii", 'i', 32, pp_thunk_snd_reinit, 'g' };
