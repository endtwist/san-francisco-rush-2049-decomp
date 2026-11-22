/*
 * profile_obstacle_stats_accumulate — adds the finished race to each player's time statistics.
 *
 * For every player in the race, in both the saved profile block (24 bytes per
 * entry from +1644) and the session copy at 0x801515F8, for entry
 * (0x8014978C - 18): adds the player's race time (+240 of the 952-byte car
 * record) to the total, bumps the count, and when the player finished
 * (0x80144018 == 1) bumps the finished count and lowers the minimum time.
 * Also adds the player's counter (+64 of the player record) to a sum and, when
 * 0x80142760 is set, bumps two further counters. Finishes by calling
 * profile_stats_commit for the player. Stops at once if a profile has no
 * resource.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the record is the 24 big-endian bytes at +1644 + 24 * (track_index - 18), read into an ObstacleStat, updated and
 * written back); the session copy is obstacle_stats[] (one record). One update routine serves both. A record outside the profile's or the
 * session's is a fault. The player's car is game_car[index] (index: the byte at +0 of the player record). pp_profile_stats_commit is
 * called directly with the handle.
 *
 * ROM: 0x800F4B8C (520 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"

void pp_profile_stats_commit(ProfileRef *handle, u8 mode);

void pp_profile_obstacle_stats_accumulate(void);

static void stat_load(ObstacleStat *s, const u8 *b)
{
    s->checksum = pb_get32(b);
    s->minimum = pb_getf(b + 4);
    s->total = pb_getf(b + 8);
    s->count = pb_get16(b + 12);
    s->finished = pb_get16(b + 14);
    s->sum = pb_get16(b + 16);
    s->enabled = pb_get16(b + 18);
    s->enabled_finished = pb_get16(b + 20);
}

static void stat_store(const ObstacleStat *s, u8 *b)
{
    pb_put32(b, s->checksum);
    pb_putf(b + 4, s->minimum);
    pb_putf(b + 8, s->total);
    pb_put16(b + 12, s->count);
    pb_put16(b + 14, s->finished);
    pb_put16(b + 16, s->sum);
    pb_put16(b + 18, s->enabled);
    pb_put16(b + 20, s->enabled_finished);
}

static void stat_add(ObstacleStat *stats, s32 player, const PlayerRec *record)
{
    const CarData *model = &NAT_AT(game_car, (u32)record->car >> 24);

    stats->total = stats->total + model->fintime;
    stats->count = (u16)(stats->count + 1);
    if (NAT_AT(lap_index, player) == 1) {
        stats->finished = (u16)(stats->finished + 1);
        if (stats->minimum == 0.0f || model->fintime < stats->minimum) {
            stats->minimum = model->fintime;
        }
    }
    stats->sum = (u16)(stats->sum + record->count);
    if (elimination_rule) {
        stats->enabled = (u16)(stats->enabled + 1);
        if (NAT_AT(lap_index, player) == 1) {
            stats->enabled_finished = (u16)(stats->enabled_finished + 1);
        }
    }
}

void pp_profile_obstacle_stats_accumulate(void)
{
    s32 player;
    s32 table = track_index - 18;

    for (player = 0; player < num_humans; player++) {
        PlayerRec *record = &NAT_AT(players, player);
        ProfileSlot *slot;
        ObstacleStat stats;
        u8 *bytes;

        if (record->handle_48 == NULL) {
            record->handle_48 = &NAT_AT(default_car, record->port);
        }
        slot = record->handle_48->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), 1644u + (u32)(table * 24), 24);
        stat_load(&stats, bytes);
        stat_add(&stats, player, record);
        stat_store(&stats, bytes);
        if (table != 0) {
            pp_fault("profile_obstacle_stats_accumulate: session record outside the one obstacle table", (u32)table);
        }
        stat_add(&obstacle_stats, player, record);
        pp_profile_stats_commit((ProfileRef *)record->handle_48, (u8)track_index);   /* default_car_t and ProfileRef are the same one-pointer record */
    }
}

PPRet pp_thunk_profile_obstacle_stats_accumulate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_obstacle_stats_accumulate();
    return r;
}
const PPPortInfo pp_info_profile_obstacle_stats_accumulate = { "profile_obstacle_stats_accumulate", 0x800F4B8Cu, "", 'v', 32, pp_thunk_profile_obstacle_stats_accumulate, 'g' };
