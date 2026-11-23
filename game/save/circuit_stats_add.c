/*
 * circuit_stats_add — adds one finished circuit race to the statistics.
 *
 * For the current player (table 0x8014A118, index byte 0x801543D4) it
 * takes the 28-byte record for the circuit kind in the player's profile
 * block (+1668 + kind * 28) and the matching record in the global table
 * at 0x80151618, and updates both: total races (+4), the count for placing
 * 1st/2nd/3rd (+6, +8, +10) taken from byte 1 of the ranking entry at
 * 0x80154450, two more counters when the s8 at 0x80142760 is non-zero (+12
 * always, +14 only when that placing byte is below 3), the running score sum
 * (+24), the best score (+16) and the best time (+20, replaced when zero or
 * when the new time at profile block +1796 is lower). A player with no
 * handle first has it pointed at the entry of the table at 0x80146150
 * selected by the player's byte 1. Finishes by calling
 * profile_circuit_commit for the profile and kind.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot -> ProfileData -> ProfileBlock (the note image,
 * native/nat_profile_blk.h: the kind is the byte at +1788, the record the 28 big-endian bytes at +1668 + 28 * kind, read into a CircuitStat,
 * updated and written back; the time to compare is the float at +1796); the session copy is circuit_stats[] (four records). One update routine
 * serves both. A kind outside the profile's four is a fault. profile_circuit_commit is called directly with the profile handle (default_car_t and ProfileRef are the one record).
 *
 * ROM: 0x800F43B8 (576 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "rom_calls.h"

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
    PlayerRec *player = &NAT_AT(players, unk_801543D4);
    ProfileSlot *slot;
    ProfileBlock *data;
    CircuitStat rec;
    s32 kind;
    f32 time;
    u8 *bytes;

    if (player->handle_48 == NULL) {
        player->handle_48 = &NAT_AT(default_car, player->port);
    }
    slot = player->handle_48->object;
    data = pb_data(slot);
    kind = (s8)*pb_at(data, 1788, 1);
    time = pb_getf(pb_at(data, 1796, 4));
    bytes = pb_at(data, 1668u + (u32)(kind * 28), 28);
    stat_load(&rec, bytes);
    stat_add(&rec, time);
    stat_store(&rec, bytes);
    stat_add(&NAT_AT(circuit_stats, kind), time);
    pp_profile_circuit_commit((ProfileRef *)player->handle_48, (u8)(s8)*pb_at(data, 1788, 1));
}

PPRet pp_thunk_circuit_stats_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_stats_add();
    return r;
}
const PPPortInfo pp_info_circuit_stats_add = { "circuit_stats_add", 0x800F43B8u, "", 'v', 32, pp_thunk_circuit_stats_add, 'g' };
