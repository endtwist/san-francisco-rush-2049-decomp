/*
 * player_coin_count -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The native function takes the player's profile chain as a third parameter that the original read from the state: the entry builds it from the player's
 * profile reference (profile_owner_of), or its default_car entry when it has none (nat_profile_owner_of), and passes it.
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "native/nat_profile_view.h"

u8 player_coin_count(s32 index, s32 lane, const ProfileOwner *owner);

static PPRet dc_thunk_player_coin_count(const PPArg *a)
{
    PPRet r;
    PlayerRec *player = &players[NAT_IDX(a[0].v.i, 4)];
    const ProfileOwner *owner = player->profile ? profile_owner_of(player->profile)
                                                : nat_profile_owner_of(&default_car[NAT_IDX(((u32)player->car >> 16) & 0xFFu, 4)]);

    memset(&r, 0, sizeof r);
    r.i = (u32)player_coin_count((s32)a[0].v.i, (s32)a[1].v.i, owner);
    return r;
}
const PPPortInfo dc_info_player_coin_count = { "player_coin_count", 0x800B78F0u, "ii", 'i', 8, dc_thunk_player_coin_count, 'g' };
