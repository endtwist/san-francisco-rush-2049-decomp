/*
 * circuit_stats_add — adds one finished circuit race to the statistics.
 *
 * For the current player it takes the 28-byte statistics record for the circuit kind from the player's profile block (the kind is
 * the session's mode byte) and the matching record of the global circuit_stats table, and updates both: total races, the count for
 * placing 1st, 2nd or 3rd (from the placing of ranking entry 0), two more counters when the elimination rule is on (the first
 * always, the second only for a placing below 3), the running score sum, the best score and the best time (replaced when zero or
 * when the session's time is lower). A player without a profile first gets the default car entry of its port. Finishes with
 * profile_circuit_commit for the profile and kind. A kind outside the four records is a fault.
 *
 * ROM: 0x800F43B8 (576 bytes)
 */
#include "native/array_bounds.h"
#include "native/profile_blk.h"

void pp_profile_circuit_commit(ProfileRef *handle, u8 kind);

void pp_circuit_stats_add(void);

static void stat_load(CircuitStat *s, const u8 *b)
{
    s32 i;

    s->checksum = pb_get32(b);
    s->total = pb_get16(b + 4);
    for (i = 0; i < 3; i++) {
        s->count[i] = pb_get16(b + 6 + 2 * i);
    }
    s->unkC = pb_get16(b + 12);
    s->unkE = pb_get16(b + 14);
    s->best = pb_get16(b + 16);
    s->bestTime = pb_getf(b + 20);
    s->sum = (s32)pb_get32(b + 24);
}

static void stat_store(const CircuitStat *s, u8 *b)
{
    s32 i;

    pb_put32(b, s->checksum);
    pb_put16(b + 4, s->total);
    for (i = 0; i < 3; i++) {
        pb_put16(b + 6 + 2 * i, s->count[i]);
    }
    pb_put16(b + 12, s->unkC);
    pb_put16(b + 14, s->unkE);
    pb_put16(b + 16, s->best);
    pb_putf(b + 20, s->bestTime);
    pb_put32(b + 24, (u32)s->sum);
}

static void stat_add(CircuitStat *rec, f32 time)
{
    u8 place = gShadowTextureId[0].place;

    rec->total = (u16)(rec->total + 1);
    if (place == 0) {
        rec->count[0] = (u16)(rec->count[0] + 1);
    } else if (place == 1) {
        rec->count[1] = (u16)(rec->count[1] + 1);
    } else if (place == 2) {
        rec->count[2] = (u16)(rec->count[2] + 1);
    }
    if (elimination_rule) {
        rec->unkC = (u16)(rec->unkC + 1);
        if (place < 3) {
            rec->unkE = (u16)(rec->unkE + 1);
        }
    }
    rec->sum = rec->sum + gShadowTextureId[0].h2;
    if (rec->best < gShadowTextureId[0].h2) {
        rec->best = gShadowTextureId[0].h2;
    }
    if (rec->bestTime == 0.0f || time < rec->bestTime) {
        rec->bestTime = time;
    }
}

void pp_circuit_stats_add(void)
{
    PlayerRec *player = &ARRAY_AT(players, current_player);
    ProfileSlot *slot;
    ProfileBlock *data;
    CircuitStat rec;
    s32 kind;
    f32 time;
    u8 *bytes;

    if (player->profile == NULL) {
        player->profile = &ARRAY_AT(default_car, player->port);
    }
    slot = player->profile->slot;
    data = pb_data(slot);
    kind = (s8)*pb_at(data, 1788, 1);
    time = pb_getf(pb_at(data, 1796, 4));
    bytes = pb_at(data, 1668u + (u32)(kind * 28), 28);
    stat_load(&rec, bytes);
    stat_add(&rec, time);
    stat_store(&rec, bytes);
    stat_add(&ARRAY_AT(circuit_stats, kind), time);
    pp_profile_circuit_commit((ProfileRef *)player->profile, (u8)(s8)*pb_at(data, 1788, 1));
}
