/*
 * sndInit — MusyX: starts the sound engine.
 *
 * Marks the engine inactive (0x8002C630), stores the voice count (limited to
 * 32, at 0x8004FA18) and the two settings (0x8004FA19, 0x8004FA1A), then
 * starts the hardware layer with hwInit(); if that returns 0 it finishes
 * with snd_init_engine(). `frequency` is passed by address and may be
 * changed to the rate the hardware really runs at. Returns the result.
 *
 * ROM: 0x80010840 (160 bytes)
 */
#include "pp_rt.h"

s32 pp_sndInit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

s32 pp_sndInit(u32 _a_frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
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
        result = (s32)pp_call_i(0x800143C0u, "iiii", "hwInit", 4, pp_ai(_fp + 0), pp_ai(pp_ld_u8(0x8004FA18u)), pp_ai(count), pp_ai(flags));
        if (result == 0)
            {
                result = (s32)pp_call_i(0x800107E0u, "i", "snd_init_engine", 1, pp_ai(pp_ld_u32(_fp + 0)));
            }
        return result;
    }
}

PPRet pp_thunk_sndInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndInit(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i, (u16)a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info_sndInit = { "sndInit", 0x80010840u, "iiiiii", 'i', 32, pp_thunk_sndInit, 'g' };
