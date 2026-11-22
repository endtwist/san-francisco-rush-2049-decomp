/*
 * track_coin_collected — tests the saved collected flag of a coin for a player.
 *
 * Returns 1 when HUD flag 8 of gstate is set. For the track selector in 0 to 5
 * it returns bit "bit" of the coins word of that track in the player's save
 * data; for 14 to 17 the coins word of stunt block (selector - 14). Other
 * selectors return 1. The data comes from the player's reference record (its
 * car's profile object) or, without one, from the profile slot of the car the
 * player drives.
 *
 * The profile chains are typed parameters (the registry thunk builds them from the state).
 *
 * ROM: 0x800F7A98 (392 bytes)
 * dc-vary: 8014978C=05000000; 8014978C=06000000; 8014978C=0D000000; 8014978C=0E000000; 8014978C=11000000; 8014978C=12000000
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/profile_types.h"
#include "native/nat_idx.h"
#include "native/nat_thunk.h"

u32 pp_track_coin_collected(const PlayerRec *player, const ProfileOwner *default_owner, const ProfileObject *ref_car, s32 bit);
u32 track_coin_collected_of_player(s32 index, s32 bit);

/* track_coin_collected @ 0x800F7A98 */
u32 pp_track_coin_collected(const PlayerRec *player, const ProfileOwner *default_owner, const ProfileObject *ref_car, s32 bit)
{
    const NlProfile *profile;
    u32 mask = 1u << (bit & 31);
    s32 selector;

    if (gstate & 8)
        return 1;
    selector = track_index;
    if (selector >= 0 && selector < 6) {
        if (player->handle_48 == NULL) {
            profile = default_owner->object->resource->fields;         /* slot +0, object +44, handle +0 */
        } else {
            if (ref_car->resource == NULL)
                return 1;
            profile = ref_car->resource->fields;
        }
        return profile->track[selector].coins & mask;                 /* +232 + selector * 96 */
    }
    if (selector >= 14 && selector < 18) {
        if (player->handle_48 == NULL)
            profile = default_owner->object->resource->fields;
        else
            profile = ref_car->resource->fields;
        return profile->stunt[selector - 14].coins & mask;            /* +456 + selector * 64 */
    }
    return 1;
}

/* The same for a player slot: the profile views of the player's default car and reference car are built from the state (the callers pass the slot index). */
u32 track_coin_collected_of_player(s32 index, s32 bit)
{
    const PlayerRec *player = &players[nat_idx(index, 4)];
    const ProfileOwner *owner = nat_profile_owner_view(nat_map_n64(&default_car[nat_idx(player->port, 4)]));
    u32 ref = player->handle_48 ? nat_map_n64(player->handle_48) : 0;
    const ProfileObject *ref_car = player->handle_48 ? nat_profile_object_view(nat_peek_u32(ref)) : NULL;

    return pp_track_coin_collected(player, owner, ref_car, bit);
}

PPRet pp_thunk_track_coin_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = track_coin_collected_of_player((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_coin_collected = { "track_coin_collected", 0x800F7A98u, "ii", 'i', 32, pp_thunk_track_coin_collected, 'g' };
