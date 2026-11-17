/*
 * players_frame_update — per-frame player clean-up.
 *
 * Clears the sim run flag (running, 0x801525F0), stops the car sounds of every car
 * (num_cars) and, unless attract mode is on (state bit 8), re-initialises the
 * rumble motors (rumble_init_all).
 *
 * ROM: 0x800D5798 (144 bytes)
 */
#include "pp_rt.h"

void pp_players_frame_update(void);

void pp_players_frame_update(void)
{
    {
        s32 i;
        u32 r;
        pp_st_s16(0x801525F0u, 0);
        for (i = 0, r = 0x8014A250u; i < (s8)pp_ld_u8(0x80152744u); i++, r = r + 2056 * 1u)
            {
                pp_call_v(0x800D5524u, "i", "car_sounds_stop", 1, pp_ai(r));
            }
        if (!(pp_ld_s32(0x801174B4u) & 8))
            {
                pp_call_v(0x800A13E8u, "", "rumble_init_all", 0);
            }
    }
}

PPRet pp_thunk_players_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_players_frame_update();
    return r;
}
const PPPortInfo pp_info_players_frame_update = { "players_frame_update", 0x800D5798u, "", 'v', 32, pp_thunk_players_frame_update, 'g' };
