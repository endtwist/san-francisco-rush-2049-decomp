/*
 * stunt_stats_add — accumulates the per-player live counters into the
 * stunt-arena statistics blocks.
 *
 * For each human player (0x8014A108) it picks the 64-byte block numbered
 * track_index - 14 in two places: the profile data reached through the
 * player's resource (offset +1292) and the session copy at 0x80151410. In
 * both blocks it keeps the maximum of the live "maximum" at +8, the maximum
 * per-frame rate (live total / 0x80140804), the running total, the frame count
 * (+0x80140804 per call), a second 16-bit counter fed from the player record
 * and ten 32-bit counters fed from the live 16-bit ones. After each player it
 * calls profile_stats_commit with the player's resource and track_index. The
 * whole call returns early if a player's resource is not loaded.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the block is the 64 big-endian bytes at +1292 + 64 * (track_index - 14), read into a StuntStat, updated and
 * written back); the session copy is stunt_stats[], the live counters stunt_scores[]. One update routine serves both. A block outside the
 * profile's four, or the session's four, is a fault. profile_stats_commit stays a registry call with the N64 address of the handle.
 *
 * ROM: 0x800F4D94 (600 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"

void pp_stunt_stats_add(void);

static void stat_load(StuntStat *s, const u8 *b)
{
    s32 j;

    s->checksum = pb_get32(b);
    s->maximum = pb_get32(b + 4);
    s->rate = pb_get32(b + 8);
    s->total = pb_get32(b + 12);
    s->frames = pb_get16(b + 16);
    s->extra = pb_get16(b + 18);
    for (j = 0; j < 10; j++) {
        s->counters[j] = pb_get32(b + 20 + 4 * j);
    }
}

static void stat_store(const StuntStat *s, u8 *b)
{
    s32 j;

    pb_put32(b, s->checksum);
    pb_put32(b + 4, s->maximum);
    pb_put32(b + 8, s->rate);
    pb_put32(b + 12, s->total);
    pb_put16(b + 16, s->frames);
    pb_put16(b + 18, s->extra);
    for (j = 0; j < 10; j++) {
        pb_put32(b + 20 + 4 * j, s->counters[j]);
    }
}

static void stat_add(StuntStat *stats, const StuntScore *live, const PlayerRec *record)
{
    u32 value;
    s32 j;

    if (stats->maximum < (u32)live->best) {
        stats->maximum = (u32)live->best;
    }
    value = (u32)pp_div_s32(live->key, stunt_rules.time_limit_minutes);
    if (stats->rate < value) {
        stats->rate = value;
    }
    stats->total = stats->total + (u32)live->key;
    stats->frames = (u16)(stats->frames + stunt_rules.time_limit_minutes);
    stats->extra = (u16)(stats->extra + record->count);
    for (j = 0; j < 10; j++) {
        stats->counters[j] = stats->counters[j] + (u32)(s32)live->hist[j];
    }
}

void pp_stunt_stats_add(void)
{
    s32 player;
    s32 selector = track_index - 14;

    for (player = 0; player < num_humans; player++) {
        PlayerRec *record = &NAT_AT(players, player);
        ProfileSlot *slot;
        StuntStat stats;
        u8 *bytes;

        if (record->handle_48 == NULL) {
            record->handle_48 = &NAT_AT(default_car, record->port);
        }
        slot = record->handle_48->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), 1292u + (u32)(selector * 64), 64);
        stat_load(&stats, bytes);
        stat_add(&stats, &NAT_AT(stunt_scores, player), record);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(stunt_stats, selector), &NAT_AT(stunt_scores, player), record);
        profile_stats_commit(nat_map_n64(record->handle_48), (u8)track_index);
    }
}

PPRet pp_thunk_stunt_stats_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_stats_add();
    return r;
}
const PPPortInfo pp_info_stunt_stats_add = { "stunt_stats_add", 0x800F4D94u, "", 'v', 32, pp_thunk_stunt_stats_add, 'g' };
