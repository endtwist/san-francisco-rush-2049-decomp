/*
 * profile_battle_stats_accumulate — adds the finished race to each player's win/count statistics.
 *
 * For every player in the race (count 0x8014A108), in both the saved profile
 * block (found through the player's handle, +1548 bytes plus 12 per entry) and
 * the session copy at 0x80151578, for entry (0x8014978C - 6): adds the other
 * players' entries of the 0x80149428 score matrix (player's row, "others") and
 * the absolute values of the matching column ("absolute"), bumps the count, and
 * bumps the win count when the player is the one in 0x80143F54, shares its team
 * (0x8012E67C) or has 0x80150B68 equal to 1. Finishes by calling
 * profile_stats_commit for the player. Stops at once if a profile has no
 * resource.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the record is the 12 big-endian bytes at +1548 + 12 * (track_index - 6), read into a BattleStat, updated and
 * written back); the session copy is battle_stats[] (eight records). One update routine serves both; the score matrix is score_grid[row * 4 +
 * column]. A record outside the profile's eight or the session's eight is a fault. pp_profile_stats_commit is called directly with the handle.
 *
 * ROM: 0x800F497C (528 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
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
    if (player == slots_80143F54_s1[0].player || NAT_AT(team_table, player) == NAT_AT(team_table, slots_80143F54_s1[0].player) ||
        NAT_AT(arr_80150B68, player) == 1) {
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

        if (record->handle_48 == NULL) {
            record->handle_48 = &NAT_AT(default_car, record->port);
        }
        slot = record->handle_48->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), 1548u + (u32)(table * 12), 12);
        stat_load(&stats, bytes);
        stat_add(&stats, player);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(battle_stats, table), player);
        pp_profile_stats_commit((ProfileRef *)record->handle_48, (u8)track_index);   /* default_car_t and ProfileRef are the same one-pointer record */
    }
}

PPRet pp_thunk_profile_battle_stats_accumulate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_battle_stats_accumulate();
    return r;
}
const PPPortInfo pp_info_profile_battle_stats_accumulate = { "profile_battle_stats_accumulate", 0x800F497Cu, "", 'v', 32, pp_thunk_profile_battle_stats_accumulate, 'g' };
