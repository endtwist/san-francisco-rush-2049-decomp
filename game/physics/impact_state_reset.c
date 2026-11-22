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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_snd_free(s32 h);

void pp_impact_state_reset(s16 slot);

/* Clears the impact state of one player: its five contact points, the scrape-loop sound (freed, handle -1), the scrape state and the three
 * sound timestamps. */
void pp_impact_state_reset(s16 slot)
{
    s32 k;
    for (k = 0; k < 5; k++) {
        ImpactPoint *point = &NAT_AT(impact_points, (s32)slot * 5 + k);
        point->flag = 0;
        point->force = 0.0f;
        point->timestamp = 0.0f;
    }
    pp_snd_free(NAT_AT(impact_snd_handle, slot));
    NAT_AT(impact_snd_handle, slot) = -1;
    NAT_AT(impact_scrape_state, slot) = 0;
    NAT_AT(impact_state_80140B10, slot).scrape_time = 0.0f;
    NAT_AT(impact_hit_time, slot) = 0.0f;
    NAT_AT(impact_kind_time, slot) = 0.0f;
}

PPRet pp_thunk_impact_state_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_impact_state_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_impact_state_reset = { "impact_state_reset", 0x800D5BB0u, "i", 'v', 32, pp_thunk_impact_state_reset, 'o' };
