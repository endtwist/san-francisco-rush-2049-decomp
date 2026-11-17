/*
 * impact_state_reset — clears one player's impact records and sound state.
 *
 * Takes a player slot. Zeroes the five 24-byte records of that player (stride 120
 * from 0x80140808: a force float, a timestamp float, a flag word), releases the
 * sound handle held in the word at 0x80140AE0[slot] (snd_free) and sets it to -1,
 * then zeroes the player's per-slot values at 0x80140A08 (u16), 0x80140B10,
 * 0x80140BE0 and 0x80142518 (floats). The IPA calling convention of the ROM passes
 * the slot in s2.
 *
 * ROM: 0x800D5BB0 (224 bytes)
 */
#include "pp_rt.h"

void pp_impact_state_reset(s16 slot)
{
    u32 s = (u32)(s32)slot;
    u32 rec = 0x80140808u + s * 120u;
    s32 k;
    for (k = 0; k < 5; k++) {
        pp_st_u32(rec + 24u * k + 0x14, 0);
        pp_st_f32(rec + 24u * k + 0x00, 0.0f);
        pp_st_f32(rec + 24u * k + 0x10, 0.0f);
    }
    pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai(pp_ld_u32(0x80140AE0u + s * 4u)));
    pp_st_u32(0x80140AE0u + s * 4u, (u32)-1);
    pp_st_u16(0x80140A08u + s * 2u, 0);
    pp_st_f32(0x80140B10u + s * 4u, 0.0f);
    pp_st_f32(0x80140BE0u + s * 4u, 0.0f);
    pp_st_f32(0x80142518u + s * 4u, 0.0f);
}

PPRet pp_thunk_impact_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_impact_state_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_impact_state_reset = { "impact_state_reset", 0x800D5BB0u, "i", 'v', 32, pp_thunk_impact_state_reset, 'o' };
