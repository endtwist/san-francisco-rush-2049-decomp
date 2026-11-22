/*
 * race_distance_stats_commit — adds the distance each local player drove to the track's distance statistics.
 *
 * Despite its name it does not place cars. For each local player (num_humans) it sets
 * the player's handle if unset, adds the race record's distance field (record + 264)
 * divided by 528 to the distance word (offset 88 of a 96-byte track block) in the
 * player's profile data and in the global table at 0x80150F88, and then commits the
 * profile (profile_stats_commit). When the byte at 0x80152570 is set, the track and
 * commit indices are shifted by 6 and 19. It returns early when the player's
 * resource is not loaded.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the distance is the big-endian word at +140 + 96 * table + 88); the session table is rank_weights[table].distance
 * (twelve records). The player's car is game_car[index] (index: the byte at +0 of the player record). A table index outside the profile's
 * progress region or the twelve records is a fault. profile_stats_commit stays a registry call with the N64 address of the handle.
 *
 * ROM: 0x800F54C0 (544 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
void pp_profile_stats_commit(ProfileRef *handle, u8 mode);

void pp_race_distance_stats_commit(void);

void pp_race_distance_stats_commit(void)
{
    s32 player;
    s32 table = track_index;
    s32 refresh = track_index;

    if (hhigh) {
        table = table + 6;
        refresh = refresh + 19;
    }
    for (player = 0; player < num_humans; player++) {
        PlayerRec *record = &NAT_AT(players, player);
        const CarData *model;
        ProfileSlot *slot;
        u8 *distance;

        if (record->handle_48 == NULL) {
            record->handle_48 = &NAT_AT(default_car, record->port);
        }
        slot = record->handle_48->object;
        if (slot->next == NULL) {
            return;
        }
        model = &NAT_AT(game_car, (u32)record->car >> 24);
        distance = pb_at(pb_data(slot), 140u + (u32)(table * 96) + 88u, 4);
        pb_put32(distance, pp_cv_u32((f32)pb_get32(distance) + model->odo / 528.0f));
        NAT_AT(rank_weights, table).distance = pp_cv_u32((f32)NAT_AT(rank_weights, table).distance + model->odo / 528.0f);
        pp_profile_stats_commit(record->handle_48, (u8)refresh);
    }
}

PPRet pp_thunk_race_distance_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_distance_stats_commit();
    return r;
}
const PPPortInfo pp_info_race_distance_stats_commit = { "race_distance_stats_commit", 0x800F54C0u, "", 'v', 32, pp_thunk_race_distance_stats_commit, 'g' };
