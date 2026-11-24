/*
 * profile_battle_stats_accumulate — adds the finished race to each player's win/count statistics.
 *
 * For every player in the race (num_humans), in both the saved profile block (found through the player's handle) and the session copy
 * battle_stats[], for entry (track_index - 6): adds the other players' entries of the score matrix score_grid (player's row, "others") and the
 * absolute values of the matching column ("absolute"), bumps the count, and bumps the win count when the player is the one in finish_order, shares
 * its team (team_table) or has tied_with_winner equal to 1. Finishes by calling profile_stats_commit for the player. Stops at once if a profile has
 * no resource.
 *
 * The player's profile is players[i].profile -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the 12 big-endian bytes of the entry, read into a BattleStat, updated and written back); the session copy is
 * battle_stats[] (eight records). One update routine serves both; the score matrix is score_grid[row * 4 + column]. A record outside the profile's
 * eight or the session's eight is a fault.
 *
 * ROM: 0x800F497C (528 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"

void pp_profile_stats_commit(ProfileRef *handle, u8 mode);

void pp_profile_battle_stats_accumulate(void);

static void stat_load(BattleStat *s, const u8 *b)
{
    s->checksum = pb_get32(b);
    s->count = pb_get16(b + 4);
    s->wins = pb_get16(b + 6);
    s->others = pb_get16(b + 8);
    s->absolute = pb_get16(b + 10);
}

static void stat_store(const BattleStat *s, u8 *b)
{
    pb_put32(b, s->checksum);
    pb_put16(b + 4, s->count);
    pb_put16(b + 6, s->wins);
    pb_put16(b + 8, s->others);
    pb_put16(b + 10, s->absolute);
}

static void stat_add(BattleStat *stats, s32 player)
{
    s32 other;
    s32 value;

    for (other = 0; other < num_humans; other++) {
        if (other != player) {
            stats->others = (u16)(stats->others + NAT_AT(score_grid, player * 4 + other));
        }
        value = NAT_AT(score_grid, other * 4 + player);
        stats->absolute = (u16)(stats->absolute + (value >= 0 ? value : -value));
    }
    stats->count = (u16)(stats->count + 1);
    if (player == finish_order[0].player || NAT_AT(team_table, player) == NAT_AT(team_table, finish_order[0].player) ||
        NAT_AT(tied_with_winner, player) == 1) {
        stats->wins = (u16)(stats->wins + 1);
    }
}

void pp_profile_battle_stats_accumulate(void)
{
    s32 player;
    s32 table = track_index - 6;

    for (player = 0; player < num_humans; player++) {
        PlayerRec *record = &NAT_AT(players, player);
        ProfileSlot *slot;
        BattleStat stats;
        u8 *bytes;

        if (record->profile == NULL) {
            record->profile = &NAT_AT(default_car, record->port);
        }
        slot = record->profile->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), 1548u + (u32)(table * 12), 12);
        stat_load(&stats, bytes);
        stat_add(&stats, player);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(battle_stats, table), player);
        pp_profile_stats_commit((ProfileRef *)record->profile, (u8)track_index);   /* default_car_t and ProfileRef are the same one-pointer record */
    }
}
