/*
 * race_stats_commit_mode2 — records each human player's race result into the
 * per-track statistics and best-time tables.
 *
 * For every human player (num_humans) and for both stat sets (the saved
 * profile's record for the current track and a second table at
 * 0x80150F88): if the player's model record is flagged eligible (+239) the
 * race time (+240) is inserted into the five-entry ascending best-time
 * list (a zero entry counts as empty); for the second set the matching
 * rank-holder bytes (0x80151AC0) and handle table (0x80151690) are shifted
 * and updated too. It then adds to the set's counters: races, updates,
 * lap-sample count and sum (0x80144018 / 0x80149A78 per player) and the
 * distance driven (model+264 / 528). Finally profile_stats_commit is
 * called with the player's handle. The track index (track_index) is
 * offset by 6 when 0x80152570 is set, and the commit argument by 19.
 * The name is the original's; the code does not assign drones.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the track's record is the 96 big-endian bytes at +140 + 96 * table, read into a RankWeights (the model's record of
 * the session table at 0x80150F88: the five best times are weight[10 .. 14]), updated and written back); the session table is rank_weights[]
 * (twelve records). One update routine serves both; the second set also shifts the rank holders: the player bytes at 0x80151AC0 + 10 + k
 * (places[2].slot[k]; the byte before the first, +9, is places[1].slot[4]) and the handle words of rank_ids[table].id[10 + k] (the N64 address of
 * the player's handle). A table outside the profile's twelve records or the session's is a fault. profile_stats_commit stays a registry call
 * with the N64 address of the handle.
 *
 * ROM: 0x800F4FEC (1236 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"

void pp_profile_stats_commit(ProfileRef *handle, u8 mode);
void pp_race_stats_commit_mode2(void);

static void stat_load(RankWeights *s, const u8 *b)
{
    s32 i;

    s->checksum = pb_get32(b);
    for (i = 10; i < 15; i++) {
        s->weight[i] = pb_getf(b + 4 + 4 * i);
    }
    s->sum = pb_getf(b + 64);
    s->flagged = pb_get16(b + 68);
    s->count = pb_get16(b + 70);
    s->samples = pb_get16(b + 78);
    s->updates = pb_get16(b + 84);
    s->distance = pb_get32(b + 88);
}

static void stat_store(const RankWeights *s, u8 *b)
{
    s32 i;

    pb_put32(b, s->checksum);
    for (i = 10; i < 15; i++) {
        pb_putf(b + 4 + 4 * i, s->weight[i]);
    }
    pb_putf(b + 64, s->sum);
    pb_put16(b + 68, s->flagged);
    pb_put16(b + 70, s->count);
    pb_put16(b + 78, s->samples);
    pb_put16(b + 84, s->updates);
    pb_put32(b + 88, s->distance);
}

/* the rank-holder byte at 0x80151AC0 + f: five bytes a row of `places` */
static s8 *holder_byte(s32 f)
{
    return &NAT_AT(places, f / 5).slot[f % 5];
}

static void stat_add(RankWeights *stats, s32 which, s32 table, s32 player, const PlayerRec *record)
{
    const CarData *model = &NAT_AT(game_car, (u32)record->car >> 24);
    f32 time;
    s32 i;
    s32 j;
    s32 sample;

    if (model->place_locked_EF) {
        time = model->fintime;
        for (i = 0; i < 5; i++) {
            if (stats->weight[10 + i] == 0.0f || time < stats->weight[10 + i]) {
                for (j = 4; j > i; j--) {
                    stats->weight[10 + j] = stats->weight[10 + j - 1];
                    if (which == 1) {
                        *holder_byte(10 + j) = *holder_byte(9 + j);
                        NAT_AT(rank_ids, table).id[10 + j] = NAT_AT(rank_ids, table).id[10 + j - 1];
                    }
                }
                stats->weight[10 + i] = time;
                if (which == 1) {
                    *holder_byte(10 + j) = (s8)player;
                    if (record->handle_48->object->note != NULL) {
                        NAT_AT(rank_ids, table).id[10 + i] = (s32)nat_map_n64(record->handle_48);
                    }
                }
                break;
            }
        }
    }
    stats->count = (u16)(stats->count + 1);
    stats->updates = (u16)(stats->updates + 1);
    stats->samples = (u16)(stats->samples + record->count);
    stats->flagged = (u16)(stats->flagged + NAT_AT(lap_index, player));
    for (sample = 0; sample < NAT_AT(lap_index, player); sample++) {
        stats->sum = stats->sum + NAT_AT(lap_times, player).t[sample];
    }
    stats->distance = pp_f2i_u32((f32)stats->distance + model->odo / 528.0f);
}

void pp_race_stats_commit_mode2(void)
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
        bytes = pb_at(pb_data(slot), 140u + (u32)(table * 96), 96);
        stat_load(&stats, bytes);
        stat_add(&stats, 0, table, player, record);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(rank_weights, table), 1, table, player, record);
        pp_profile_stats_commit((ProfileRef *)record->handle_48, (u8)refresh);  /* the handle record: a default_car entry, whose one word is the slot */
    }
}

PPRet pp_thunk_race_stats_commit_mode2(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_stats_commit_mode2();
    return r;
}
const PPPortInfo pp_info_race_stats_commit_mode2 = { "race_stats_commit_mode2", 0x800F4FECu, "", 'v', 32, pp_thunk_race_stats_commit_mode2, 'g' };
