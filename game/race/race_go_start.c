/*
 * race_go_start — the start of play.
 *
 * Starts every car's sounds (0x800D5E64), sets 0x8011EAE4, and sets the sim run
 * flag (running, 0x801525F0).
 *
 * ROM: 0x800D60AC (180 bytes)
 */
#include "pp_rt.h"

void pp_race_go_start(void);

void pp_race_go_start(void)
{
    {
        u32 rec;
        s32 i;
        if ((pp_ld_s32(0x801174B4u) & 8) || (pp_ld_s32(0x801174B4u) & 8126464))
            {
                for (i = 0, rec = 0x8014A250u; i < (s8)pp_ld_u8(0x80152744u); i++, rec += 2056 * 1u)
                    {
                        pp_call_v(0x800D5E64u, "i", "car_sounds_start", 1, pp_ai(rec));
                    }
            }
        if (!(pp_ld_s32(0x801174B4u) & 8))
            {
                pp_st_s8(0x8011EAE4u, 1);
            }
        pp_st_s16(0x801525F0u, 1);
    }
}

PPRet pp_thunk_race_go_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_go_start();
    return r;
}
const PPPortInfo pp_info_race_go_start = { "race_go_start", 0x800D60ACu, "", 'v', 32, pp_thunk_race_go_start, 'g' };
