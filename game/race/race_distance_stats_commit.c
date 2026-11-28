/*
 * race_distance_stats_commit — adds the distance each local player drove to the track's distance statistics.
 *
 * Despite its name it does not place cars. For each local player (num_humans) it sets the player's handle if unset, adds the race record's distance
 * field (record + 264) divided by 528 to the distance word (offset 88 of a 96-byte track block) in the player's profile data and in the global table
 * at rank_weights, and then commits the profile (profile_stats_commit). When the byte at hhigh is set, the track and commit indices are shifted by 6
 * and 19. It returns early when the player's resource is not loaded.
 *
 * Native: the player's profile is players[i].profile -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/profile_blk.h: the distance is a big-endian word of the table's record); the session table is rank_weights[table].distance (twelve
 * records). The player's car is game_car[index] (index: the first byte of the player record).
 *
 * ROM: 0x800F54C0 (544 bytes)
 */
#include "native/array_bounds.h"
#include "native/profile_blk.h"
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
        PlayerRec *record = &ARRAY_AT(players, player);
        const CarData *model;
        ProfileSlot *slot;
        u8 *distance;

        if (record->profile == NULL) {
            record->profile = &ARRAY_AT(default_car, record->port);
        }
        slot = record->profile->slot;
        if (slot->next == NULL) {
            return;
        }
        model = &ARRAY_AT(game_car, (u32)record->car >> 24);
        distance = pb_at(pb_data(slot), 140u + (u32)(table * 96) + 88u, 4);
        pb_put32(distance, pp_cv_u32((f32)pb_get32(distance) + model->odo / 528.0f));
        ARRAY_AT(rank_weights, table).distance = pp_cv_u32((f32)ARRAY_AT(rank_weights, table).distance + model->odo / 528.0f);
        pp_profile_stats_commit(record->profile, (u8)refresh);
    }
}
