/*
 * race_stats_commit — end-of-race stats commit.
 *
 * Updates the per-track records and stats in each player's file and in the
 * globals, writes the team results, and marks the file as changed.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h): the track's statistics record is the 96 big-endian bytes at +140 + 96 * table, read into a RankWeights (the
 * session table rank_weights[] has the same layout: the five best lap times weight[0 .. 4], the five best mean times weight[5 .. 9]), updated
 * and written back. One update routine serves both sets; the second set also shifts the rank holders: the player bytes at 0x80151AC0 + k
 * (places[k / 5].slot[k % 5]) and the handle words rank_ids[table].id[k] (the N64 address of the player's handle). A table outside the
 * profile's twelve records or the session's is a fault. profile_stats_commit stays a registry call with the N64 address of the handle.
 *
 * ROM: 0x800F56E0 (2072 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"
void pp_profile_stats_commit(ProfileRef *handle, u8 mode);

void pp_race_stats_commit(void);

static void stat_load(RankWeights *s, const u8 *b)
{
    s32 i;

    s->checksum = pb_get32(b);
    for (i = 0; i < 10; i++) {
        s->weight[i] = pb_getf(b + 4 + 4 * i);
    }
    s->sum = pb_getf(b + 64);
    s->flagged = pb_get16(b + 68);
    s->count = pb_get16(b + 70);
    s->first_count = pb_get16(b + 72);
    s->second_count = pb_get16(b + 74);
    s->third_count = pb_get16(b + 76);
    s->samples = pb_get16(b + 78);
    s->flag_count = pb_get16(b + 80);
    s->flag_all_samples_count = pb_get16(b + 82);
    s->distance = pb_get32(b + 88);
}

static void stat_store(const RankWeights *s, u8 *b)
{
    s32 i;

    pb_put32(b, s->checksum);
    for (i = 0; i < 10; i++) {
        pb_putf(b + 4 + 4 * i, s->weight[i]);
    }
    pb_putf(b + 64, s->sum);
    pb_put16(b + 68, s->flagged);
    pb_put16(b + 70, s->count);
    pb_put16(b + 72, s->first_count);
    pb_put16(b + 74, s->second_count);
    pb_put16(b + 76, s->third_count);
    pb_put16(b + 78, s->samples);
    pb_put16(b + 80, s->flag_count);
    pb_put16(b + 82, s->flag_all_samples_count);
    pb_put32(b + 88, s->distance);
}

/* the rank-holder byte at 0x80151AC0 + f: five bytes a row of `places` */
static s8 *holder_byte(s32 f)
{
    return &NAT_AT(places, f / 5).slot[f % 5];
}

/* insert `value` into the five-entry ascending list weight[base .. base + 4] (a zero entry is empty); for the session set (which == 1)
 * the rank holders and the handle words move with it */
static void list_insert(RankWeights *stats, s32 which, s32 base, f32 value, s32 table, s32 player, const PlayerRec *record)
{
    s32 rank;
    s32 shift;

    for (rank = 0; rank < 5; rank++) {
        if (stats->weight[base + rank] == 0.0f || value < stats->weight[base + rank]) {
            for (shift = 4; shift > rank; shift--) {
                stats->weight[base + shift] = stats->weight[base + shift - 1];
                if (which == 1) {
                    *holder_byte(base + shift) = *holder_byte(base + shift - 1);
                    NAT_AT(rank_ids, table).id[base + shift] = NAT_AT(rank_ids, table).id[base + shift - 1];
                }
            }
            stats->weight[base + rank] = value;
            if (which == 1) {
                *holder_byte(base + rank) = (s8)player;
                if (record->handle_48->object->note != NULL) {
                    NAT_AT(rank_ids, table).id[base + rank] = (s32)nat_map_n64(record->handle_48);
                }
            }
            break;
        }
    }
}

static void stat_add(RankWeights *stats, s32 which, s32 table, s32 player, const PlayerRec *record)
{
    const CarData *model = &NAT_AT(game_car, (u32)record->car >> 24);
    s32 laps = NAT_AT(lap_index, player);
    s32 lap;

    for (lap = 0; lap < laps; lap++) {
        list_insert(stats, which, 0, NAT_AT(lap_times, player).t[lap], table, player, record);
    }
    if (laps > 0) {
        f32 mean = (f32)0;

        for (lap = 0; lap < laps; lap++) {
            mean = mean + NAT_AT(lap_times, player).t[lap];
        }
        mean = mean / (f32)(u32)laps;
        list_insert(stats, which, 5, mean, table, player, record);
    }
    if (model->place_locked_EF) {
        stats->count = (u16)(stats->count + 1);
        if (model->place_EE == 0 && num_cars >= 2) {
            stats->first_count = (u16)(stats->first_count + 1);
        } else if (model->place_EE == 1 && num_cars >= 3) {
            stats->second_count = (u16)(stats->second_count + 1);
        } else if (model->place_EE == 2 && num_cars >= 4) {
            stats->third_count = (u16)(stats->third_count + 1);
        }
        if (elimination_rule) {
            stats->flag_count = (u16)(stats->flag_count + 1);
            if (total_laps == laps) {
                stats->flag_all_samples_count = (u16)(stats->flag_all_samples_count + 1);
            }
        }
    }
    stats->samples = (u16)(stats->samples + record->count);
    stats->flagged = (u16)(stats->flagged + laps);
    for (lap = 0; lap < laps; lap++) {
        stats->sum = stats->sum + NAT_AT(lap_times, player).t[lap];
    }
    stats->distance = pp_f2i_u32((f32)stats->distance + model->odo / 528.0f);
}

void pp_race_stats_commit(void)
{
    s32 player;
    s32 course = track_index;
    s32 resource_course = track_index;

    if (hhigh) {
        course = course + 6;
        resource_course = resource_course + 19;
    }
    for (player = 0; player < num_humans; player++) {
        PlayerRec *record = &NAT_AT(players, player);
        ProfileSlot *slot;
        RankWeights stats;
        u8 *bytes;

        if (record->handle_48 == NULL) {
            record->handle_48 = &NAT_AT(default_car, record->port);
        }
        slot = record->handle_48->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), 140u + (u32)(course * 96), 96);
        stat_load(&stats, bytes);
        stat_add(&stats, 0, course, player, record);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(rank_weights, course), 1, course, player, record);
        pp_profile_stats_commit(record->handle_48, (u8)resource_course);
    }
}

PPRet pp_thunk_race_stats_commit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_stats_commit();
    return r;
}
const PPPortInfo pp_info_race_stats_commit = { "race_stats_commit", 0x800F56E0u, "", 'v', 32, pp_thunk_race_stats_commit, 'g' };
