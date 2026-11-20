/*
 * track_coin_mark_collected — sets a bit in the player's saved track record and saves the profile.
 *
 * Despite its name it does no interpolation. It does nothing while game state bit 3 (value 8) is
 * set. Otherwise, with `player` the slot in the player table at 0x8014A118 and `bit`
 * the bit number, it ORs (1 << bit) into two 16-bit fields (offsets 232 and 808) of
 * the track's 96-byte block when track_index is 0..5, or into one 16-bit field
 * (offset 456) of the track's 64-byte block when track_index is 14..17. The data is
 * reached through the object table at 0x80146150 when the player has no handle, and
 * through the handle's object otherwise; in the handle case it also calls
 * profile_coins_commit(handle, track_index).
 *
 * Native: the profile is the loader's NlProfile reached through the chain of profile_types.h (the default slot of the player's selector, or the
 * player's handle): track[track_index].coins and track[track_index + 6].coins (the two 96-byte-block fields), stunt[track_index - 14].coins. The
 * commit stays a registry call on the handle's address (profile_coins_commit converts in its own task; the registry thunk takes the address).
 * The harness thunk (nat_profile_rw.h) parses the profile out of the state, flushes it before the commit and at the end.
 *
 * ROM: 0x800F7C20 (528 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/nat_profile_rw.h"
#include "rom_calls.h"

void pp_track_coin_mark_collected(s32 player, s32 bit, const ProfileOwner *default_owner, const ProfileOwner *own);

/* the player's profile selector: byte 1 of the first word of the record (big-endian) */
static u32 player_selector(const PlayerRec *player)
{
    return ((u32)player->car >> 16) & 0xFFu;
}

/* track_coin_mark_collected @ 0x800F7C20 */
void pp_track_coin_mark_collected(s32 index, s32 bit, const ProfileOwner *default_owner, const ProfileOwner *own)
{
    const PlayerRec *player = &players[NAT_IDX(index, 4)];
    s32 mode = track_index;
    u32 mask;
    NlProfile *profile;
    if (gstate & 8)
        return;
    if (mode >= 0 && mode < 6) {
        mask = 1u << (bit & 31);
        if (player->handle_48 == NULL) {
            profile = default_owner->object->resource->fields;
            profile->track[mode].coins = (u16)(profile->track[mode].coins | mask);
            profile->track[mode + 6].coins = (u16)(profile->track[mode + 6].coins | mask);
        } else if (own->object->resource != NULL) {
            profile = own->object->resource->fields;
            profile->track[mode].coins = (u16)(profile->track[mode].coins | mask);
            profile->track[mode + 6].coins = (u16)(profile->track[mode + 6].coins | mask);
            NAT_CALL(nat_profile_flush(), (void)0);
            profile_coins_commit(nat_map_n64(player->handle_48), (u8)mode);
        }
    } else if (mode >= 14 && mode < 18) {
        mask = 1u << (bit & 31);
        if (player->handle_48 == NULL) {
            profile = default_owner->object->resource->fields;
            profile->stunt[mode - 14].coins = (u16)(profile->stunt[mode - 14].coins | mask);
        } else {
            profile = own->object->resource->fields;
            profile->stunt[mode - 14].coins = (u16)(profile->stunt[mode - 14].coins | mask);
            NAT_CALL(nat_profile_flush(), (void)0);
            profile_coins_commit(nat_map_n64(player->handle_48), (u8)mode);
        }
    }
}

PPRet pp_thunk_track_coin_mark_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    const PlayerRec *player = &players[NAT_IDX(a[0].v.i, 4)];
    const ProfileOwner *default_owner = nat_profile_owner_rw(nat_map_n64(&default_car[NAT_IDX(player_selector(player), 4)]));
    const ProfileOwner *own = player->handle_48 != NULL ? nat_profile_owner_rw(nat_map_n64(player->handle_48)) : NULL;
    pp_track_coin_mark_collected((s32)a[0].v.i, (s32)a[1].v.i, default_owner, own);
    nat_profile_flush();
    nat_profile_release();
    return r;
}
const PPPortInfo pp_info_track_coin_mark_collected = { "track_coin_mark_collected", 0x800F7C20u, "ii", 'v', 32, pp_thunk_track_coin_mark_collected, 'g' };
