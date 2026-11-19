/*
 * player_coin_count — counts a player's coins for the current track and mode.
 * Returns the coin count of player index, read from the player's profile record
 * for the current track (track_index) and mode. lane is the bit mask the count
 * uses (0xFF00 or 0xFF).
 *
 * Native: the player is players[index] (its handle word is the N64 address of the profile slot, default_car[selector], set on first use; the
 * selector is the byte at +1 of the first word, `car`), the profile is reached through the typed chain of profile_types.h (slot, object,
 * resource, NlProfile) that the thunk builds from the handle; the coins are NlProfile.track[mode].coins (modes 0..5) and
 * NlProfile.stunt[mode - 14].coins (modes 14..17). The bit count is the callee unl_bitcount (a direct call in the end state; under the
 * harness its registry call is replayed).
 *
 * ROM: 0x800B78F0 (336 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/profile_types.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
#undef player_coin_count   /* rom_calls.h names the callers' macro; this file defines the function */

u8 player_coin_count(s32 index, s32 lane, const ProfileOwner *owner);
s32 pp_unl_bitcount(u32 x, u8 n);

/* the player's profile selector: byte 1 of the first word of the record (big-endian) */
static u32 player_selector(const PlayerRec *player)
{
    return ((u32)player->car >> 16) & 0xFFu;
}

/* player_coin_count @ 0x800B78F0 */
u8 player_coin_count(s32 index, s32 lane, const ProfileOwner *owner)
{
    s32 mode = track_index;
    u32 bits;
    s32 count;
    PlayerRec *player = &players[NAT_IDX(index, 4)];

    if (mode >= 0 && mode < 6) {
        const ProfileResource *resource;

        if (player->handle_48 == 0)
            player->handle_48 = nat_map_n64(&default_car[NAT_IDX(player_selector(player), 4)]);
        resource = owner->object->resource;
        if (resource == NULL)
            return 16;
        bits = resource->fields->track[mode].coins;
    } else if (mode >= 14 && mode < 18) {
        if (player->handle_48 == 0)
            player->handle_48 = nat_map_n64(&default_car[NAT_IDX(player_selector(player), 4)]);
        bits = owner->object->resource->fields->stunt[mode - 14].coins;
    } else {
        bits = 0;
    }
    if (lane != 0) {
        u32 mask;

        if (lane == 1)
            mask = 65280;
        else
            mask = 255;
        bits = bits & mask;
    }
    NAT_CALL(count = unl_bitcount(bits, 16), count = pp_unl_bitcount(bits, 16));
    return (u8)count;
}

PPRet pp_thunk_player_coin_count(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    PlayerRec *player = &players[NAT_IDX(a[0].v.i, 4)];
    u32 handle = player->handle_48 ? player->handle_48 : nat_map_n64(&default_car[NAT_IDX(player_selector(player), 4)]);

    r.i = player_coin_count((s32)a[0].v.i, (s32)a[1].v.i, nat_profile_owner_view(handle));
    return r;
}
const PPPortInfo pp_info_player_coin_count = { "player_coin_count", 0x800B78F0u, "ii", 'i', 8, pp_thunk_player_coin_count, 'g' };
