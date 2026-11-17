/*
 * snd_listeners_init — creates a 3D-sound listener for every player.
 *
 * Does nothing if debug_flags (0x801174B4) has bit 8 set. Otherwise, for each
 * of the num_humans (s16 0x8014A108) player records (76 bytes from 0x8014A118),
 * it stores in +68 a listener from snd_listener_add (vectors at 0x801141B0,
 * 0x801141B0, 0x801141A4 and 0x80114198), or -1 when game_mode (0x8014A110) is 2
 * and the record's first byte is nonzero. It then calls 0x800C9210 with the
 * byte 0x80146115 divided by 10.0 and the f32 at 0x801241AC.
 *
 * ROM: 0x800D6530 (352 bytes)
 */
#include "pp_rt.h"

void pp_snd_listeners_init(void);

void pp_snd_listeners_init(void)
{
    {
        u32 record;
        if (!(pp_ld_s32(0x801174B4u) & 8))
            {
                for (record = 0x8014A118u; record < 0x8014A118u + (u32)(s32)pp_ld_s16(0x8014A108u) * 76u; ({ u32 _o = record; record += 76u; _o; }))
                    {
                        if (pp_ld_s32(0x8014A110u) != 2 || pp_ld_u8(record + 0 /*.fields*/ + 0 * 1u) == 0)
                            pp_st_s32(record + 68 /*.message*/, (s32)pp_call_i(0x800D63ECu, "iiii", "snd_listener_add", 4, pp_ai(0x801141B0u), pp_ai(0x801141B0u), pp_ai(0x801141A4u), pp_ai(0x80114198u)));
                        else
                            pp_st_s32(record + 68 /*.message*/, -1);
                    }
                pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)pp_ld_s8(0x80146115u) / 1.0e1f), pp_af(pp_ld_f32(0x801241ACu)), pp_ai(0), pp_ai(1));
            }
    }
}

PPRet pp_thunk_snd_listeners_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_init();
    return r;
}
const PPPortInfo pp_info_snd_listeners_init = { "snd_listeners_init", 0x800D6530u, "", 'v', 32, pp_thunk_snd_listeners_init, 'g' };
