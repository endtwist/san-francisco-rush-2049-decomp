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
 * Native: the player records are players[] (the loop bound is checked against its length), the flags word is gstate and the byte at 0x80146115
 * options.sfx_volume. snd_listener_add and snd_master_volume_queue are registry calls: the vectors go to the first as the N64 addresses of the
 * model's float triples, its result (the listener node's address, or -1) is the player's handle word.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);

void pp_snd_listeners_init(void);

void pp_snd_listeners_init(void)
{
    s32 i;
    if (!(gstate & 8)) {
        for (i = 0; i < num_humans; i++) {
            if (game_mode != 2 || NAT_AT(players, i).raw_0 == 0)
                players[i].handle_44 = snd_listener_add(nat_map_n64(&unk_801141B0), nat_map_n64(&unk_801141B0), nat_map_n64(&unk_801141A4),
                                                        nat_map_n64(&arr_80114198[0]));
            else
                players[i].handle_44 = -1;
        }
        pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, unk_801241AC, 0, 1);
    }
}

PPRet pp_thunk_snd_listeners_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_listeners_init();
    return r;
}
const PPPortInfo pp_info_snd_listeners_init = { "snd_listeners_init", 0x800D6530u, "", 'v', 32, pp_thunk_snd_listeners_init, 'g' };
