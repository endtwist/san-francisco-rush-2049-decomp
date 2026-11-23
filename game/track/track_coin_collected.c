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
 * Native: the profile is the typed chain of the model: the player's handle (players[i].handle_48, a default_car entry; without one the
 * entry of the player's port) -> its ProfileSlot (+0) -> the slot's data link (+44, ProfileSlot.next) -> the ProfileBlock (+0, ProfileData.data),
 * the note image of the profile. The coins words are big-endian halfwords of the block's byte regions: the track blocks start at +0x8C, 96 bytes
 * each, coins at +0x5C; the stunt blocks at +0x50C, 64 bytes each, coins at +0x3C. A slot that has no object or no block (the original read
 * through address 0) is a fault; a reference record without a data link returns 1 on the track branch.
 *
 * ROM: 0x800F7A98 (392 bytes)
 * dc-vary: 8014978C=05000000; 8014978C=06000000; 8014978C=0D000000; 8014978C=0E000000; 8014978C=11000000; 8014978C=12000000
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_profile_blk.h"

#define PROFILE_TRACK_BASE 0x8Cu        /* first track block of the profile image */
#define PROFILE_TRACK_SIZE 96u
#define PROFILE_TRACK_COINS 0x5Cu
#define PROFILE_STUNT_BASE 0x50Cu       /* first stunt block */
#define PROFILE_STUNT_SIZE 64u
#define PROFILE_STUNT_COINS 0x3Cu

u32 track_coin_collected_of_player(s32 index, s32 bit);

/* the coins halfword at byte `off` of the slot's profile block */
static u32 coins_at(const ProfileSlot *slot, u32 off)
{
    return pb_get16(pb_at(pb_data(slot), off, 2));
}

/* track_coin_collected @ 0x800F7A98, for the player slot `index` (the callers pass the slot index) */
u32 track_coin_collected_of_player(s32 index, s32 bit)
{
    const PlayerRec *player = &players[nat_idx(index, 4)];
    u32 mask = 1u << (bit & 31);
    s32 selector;

    if (gstate & 8)
        return 1;
    selector = track_index;
    if (selector >= 0 && selector < 6) {
        const ProfileSlot *slot;

        if (player->handle_48 == NULL) {
            slot = default_car[nat_idx(player->port, 4)].object;      /* slot +0, object +44, handle +0 */
        } else {
            slot = player->handle_48->object;
            if (slot->next == NULL)
                return 1;
        }
        return coins_at(slot, PROFILE_TRACK_BASE + (u32)selector * PROFILE_TRACK_SIZE + PROFILE_TRACK_COINS) & mask;
    }
    if (selector >= 14 && selector < 18) {
        const ProfileSlot *slot = player->handle_48 == NULL ? default_car[nat_idx(player->port, 4)].object : player->handle_48->object;

        return coins_at(slot, PROFILE_STUNT_BASE + (u32)(selector - 14) * PROFILE_STUNT_SIZE + PROFILE_STUNT_COINS) & mask;
    }
    return 1;
}

PPRet pp_thunk_track_coin_collected(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = track_coin_collected_of_player((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_track_coin_collected = { "track_coin_collected", 0x800F7A98u, "ii", 'i', 32, pp_thunk_track_coin_collected, 'g' };
