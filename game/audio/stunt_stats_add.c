/*
 * stunt_stats_add — accumulates the per-player live counters into the stunt-arena statistics blocks.
 *
 * For each human player (num_humans) it picks the statistics block numbered track_index - 14 in two places: the profile data reached through
 * the player's resource and the session copy stunt_stats. In both blocks it keeps the maximum of the live best, the maximum per-frame rate
 * (live key / stunt_rules.time_limit_minutes), the running total, the frame count (plus time_limit_minutes per call), a second 16-bit counter
 * fed from the player record and ten 32-bit counters fed from the live 16-bit histogram. After each player it calls profile_stats_commit with
 * the player's resource and track_index. The whole call returns early if a player's resource is not loaded.
 *
 * The player's profile is players[i].profile -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the block is a big-endian record, read into a StuntStat, updated and written back); the live counters are
 * stunt_scores[]. One update routine serves both. A block outside the profile's four, or the session's four, is a fault.
 *
 * ROM: 0x800F4D94 (600 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"

#define STUNT_BLOCKS_OFFSET 1292u   /* the stunt-arena statistics blocks in the profile data */
#define STUNT_BLOCK_SIZE 64

void pp_profile_stats_commit(ProfileRef *handle, u8 mode);   /* save/profile_stats_commit.c */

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

        if (record->profile == NULL) {
            record->profile = &NAT_AT(default_car, record->port);
        }
        slot = record->profile->object;
        if (slot->next == NULL) {
            return;
        }
        bytes = pb_at(pb_data(slot), STUNT_BLOCKS_OFFSET + (u32)(selector * STUNT_BLOCK_SIZE), STUNT_BLOCK_SIZE);
        stat_load(&stats, bytes);
        stat_add(&stats, &NAT_AT(stunt_scores, player), record);
        stat_store(&stats, bytes);
        stat_add(&NAT_AT(stunt_stats, selector), &NAT_AT(stunt_scores, player), record);
        pp_profile_stats_commit((ProfileRef *)record->profile, (u8)track_index);   /* the handle is a default_car entry */
    }
}
