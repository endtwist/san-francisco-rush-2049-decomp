/*
 * snd_reinit — MusyX: restarts the engine at a new rate.
 *
 * Like sndInit(), but uses hw_reinit() (no new AI thread) for the hardware
 * side before snd_init_engine().
 *
 * ROM: 0x800108E0 (160 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_reinit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

s32 pp_snd_reinit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_frequency);
    {
        s32 result;
        pp_st_u8(0x8002C630u, 0);
        if (voices <= 32)
            {
                pp_st_u8(0x8004FA18u, voices);
            }
        else
            {
                pp_st_u8(0x8004FA18u, 32);
            }
        pp_st_u8(0x8004FA19u, setting1);
        pp_st_u8(0x8004FA1Au, setting2);
        result = (s32)pp_call_i(0x80014434u, "iiii", "hw_reinit", 4, pp_ai(_fp + 0), pp_ai(pp_ld_u8(0x8004FA18u)), pp_ai(count), pp_ai(flags));
        if (result == 0)
            {
                result = (s32)pp_call_i(0x800107E0u, "i", "snd_init_engine", 1, pp_ai(pp_ld_u32(_fp + 0)));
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
