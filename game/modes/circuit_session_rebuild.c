/*
 * circuit_session_rebuild — rebuilds the circuit session from the local player's saved session record.
 *
 * Reads the session record (profile data +1780) of the local player and seeds the
 * generator at 0x80154658 from it. From the record's mode it works out the number of
 * tracks and the schedule length (0x80154640, circuit). It picks distinct random ids
 * (0..54) for the computer opponents, shuffles their skill tables (from skill_rows) among
 * them, and builds the schedule rows at circuit_schedule (5 bytes per race: track, direction,
 * extra flags and two random choices; in mode 3 each track is used at most four times and
 * consecutive races differ). It then fills the six standings rows at gShadowTextureId (76 bytes
 * each): the scores come from the record's stored values (the circuit_score_rows table) when its
 * flag is set, otherwise from the packed result bits, and the rows are ranked by score.
 * The file holds private copies of the generator step (rand_r, ROM 0x800D50E4) and the
 * bounded random helper.
 *
 * ROM: 0x800F34D8 (3568 bytes)
 * Native: no callee and no emulated frame. The session record is the loader's NlProfSession of the player's profile (the chain players[current].profile ->
 * ProfileOwner, made by nat_profile_view_of from the typed chain: profile +1780 is `session`, its bytes +6 / +8 / +9 / +12 / +20 are f6 / b8 / b9 / w12 / bits); the generator is circuit.seed
 * (0x80154658); the schedule rows are circuit_schedule (track, direction, mirror) and circuit_schedule (the two choices at +3 / +4); the standings rows are
 * gShadowTextureId (races, points, skill, h2, place, id); the skill rows are skill_rows; the result scale is place_points, which the ROM lays out in front of
 * circuit_mode (a result value of 6 or 7 reads the first two track counts, as the original did); the order tables of the original's frame are two local arrays.
 * The exchanges the original did with three exclusive-ors are swaps (the two elements are never the same one).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/profile_types.h"
#include "native/nat_profile_view.h"
#include "modes/modes.h"

void pp_circuit_session_rebuild(const ProfileOwner *owner);

/* rand_r @ 0x800D50E4: the linear congruential step, the result the bits 16 to 30 of the new seed */
static s32 rand_r_step(u32 *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (s32)((*seed >> 16) & 32767);
}

/* irand: a random value in 0..max from the session generator */
static u16 irand(u16 max)
{
    return (u16)pp_rem_u32((u32)rand_r_step(&circuit.seed), (u32)(max + 1));
}

/* the points of a finishing position: the six scale words, and for the values 6 and 7 the two words that follow them in the ROM's table (circuit_mode[0..1]) */
static s32 position_points(u32 position)
{
    if (position < 6)
        return place_points[position];
    return NAT_AT(circuit_mode, position - 6).track_count;
}

/* the schedule row of race i: the track and direction of the next race of a mode 3 circuit (each track at most four times, never the same one twice running,
 * and no (track, direction, mirror) triple twice) */
static void schedule_random_row(s32 i, s32 n)
{
    circuit_schedule_t *row = &NAT_AT(circuit_schedule, i);
    s32 k;
    s32 r;

    row->track = (u8)irand((u16)(n - 1));
    row->direction = (u8)(u16)(rand_r_step(&circuit.seed) & 1);
    row->mirror = (u8)irand(1);
    if (i == 0)
        return;
    k = 0;
    while ((row->track == circuit_schedule[i - 1].track && k < n) || NAT_AT(track_use_count, row->track) == 4) {
        row->track = (u8)(row->track + 1);
        if (row->track >= n)
            row->track = 0;
        k++;
    }
    for (;;) {
        for (k = 0; k < i; k++) {
            if (row->track == circuit_schedule[k].track && row->direction == circuit_schedule[k].direction && row->mirror == circuit_schedule[k].mirror) {
                r = (row->direction | (row->mirror << 1)) + 1;
                r = pp_rem_s32(r, 4);
                row->direction = (u8)(r & 1);
                row->mirror = (u8)((r >> 1) & 1);
                break;
            }
        }
        if (k == i)
            break;
    }
}

void pp_circuit_session_rebuild(const ProfileOwner *owner)
{
    const NlProfSession *info = &owner->object->resource->fields->session;
    s32 order[6];
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    s32 r;
    s32 x;
    s32 cnt;
    s32 m;
    s32 t;
    s32 mode = info->b8;

    circuit.seed = info->w12;
    n = NAT_AT(circuit_mode, mode).track_count;
    if (expansion_pak == 0 && n >= 5)
        n = 5;
    if (mode == 3)
        circuit_race_count = (s8)(n * 4);
    else
        circuit_race_count = (s8)(n * 2);
    circuit.race_index = (s8)(info->b9 < circuit_race_count - 1 ? (s32)info->b9 : circuit_race_count - 1);
    for (i = 0; i < n; i++)
        NAT_AT(track_use_count, i) = 0;
    cnt = 6 - num_humans;
    for (i = 0; i < cnt; i++) {
        s32 duplicate;

        do {
            NAT_AT(gShadowTextureId, i + num_humans).id_vj_id = (u8)irand(54);
            duplicate = 0;
            for (j = 0; j < i; j++) {
                if (NAT_AT(gShadowTextureId, i + num_humans).id_vj_id == NAT_AT(gShadowTextureId, j + num_humans).id_vj_id) {
                    duplicate = 1;
                    break;
                }
            }
        } while (duplicate);
    }
    for (i = 0; i < cnt; i++)
        NAT_AT(order, i) = i;
    for (i = 0; i < cnt; i++) {
        do {
            k = irand((u16)(cnt - 1));
        } while (i == k);
        t = NAT_AT(order, i);
        NAT_AT(order, i) = NAT_AT(order, k);
        NAT_AT(order, k) = t;
    }
    for (i = 0; i < cnt; i++)
        for (k = 0; k != 12; k++)
            NAT_AT(gShadowTextureId, NAT_AT(order, i) + num_humans).skill[k] = (s16)NAT_AT(skill_rows, i).skill[k];
    for (k = 0; k < 12; k++) {
        do {
            x = irand(11);
        } while (k == x);
        for (i = 0; i < cnt; i++) {
            gShadowTextureId_t *racer = &NAT_AT(gShadowTextureId, NAT_AT(order, i) + num_humans);
            s16 tmp = racer->skill[k];

            racer->skill[k] = racer->skill[x];
            racer->skill[x] = tmp;
        }
    }
    for (i = 0; i <= circuit.race_index; i++) {
        if (mode == 3) {
            schedule_random_row(i, n);
            NAT_AT(track_use_count, circuit_schedule[i].track)++;
        } else {
            NAT_AT(circuit_schedule, i).track = (u8)pp_rem_s32(i, n);
            NAT_AT(circuit_schedule, i).direction = (u8)(i >= n);
        }
        r = irand(NAT_AT(circuit_fog_roll_max, mode).lo);
        NAT_AT(circuit_schedule, i).fog_level = (u8)(r < 4 ? 0 : (r < 7 ? 1 : (r < 9 ? 2 : 3)));
        NAT_AT(circuit_schedule, i).wind_level = (u8)irand(NAT_AT(circuit_wind_roll_max, mode).lo);
    }
    m = 6 - (num_humans == 1 ? 0 : 2);
    for (i = 0; i < m; i++) {
        gShadowTextureId_t *racer = &NAT_AT(gShadowTextureId, i);
        s32 port = NAT_AT(players, current_player).port;

        racer->h2 = (u16)(info->f6 ? (s32)NAT_AT(circuit_score_rows, port).score[i] : 0);
        for (j = 0; j < info->b9; j++) {
            if (info->f6 && j < NAT_AT(code_race_count, port)) {
                NAT_AT(racer->races, j) = 6;
                NAT_AT(racer->points, j) = 0;
            } else {
                NAT_AT(racer->races, j) = 0;
                for (r = 0, x = j * 3; r < 3; r++, x++)
                    NAT_AT(racer->races, j) = (u8)(NAT_AT(racer->races, j) | (((NAT_AT(info->bits, i * 9 + (x >> 3)) >> (x & 7)) & 1) << r));
                NAT_AT(racer->points, j) = (u8)position_points(NAT_AT(racer->races, j));
                racer->h2 = (u16)(racer->h2 + NAT_AT(racer->points, j));
            }
        }
        for (; j < circuit_race_count; j++) {
            NAT_AT(racer->races, j) = 6;
            NAT_AT(racer->points, j) = 0;
        }
    }
    for (; i < 6; i++) {
        gShadowTextureId_t *racer = &NAT_AT(gShadowTextureId, i);

        racer->h2 = 0;
        for (j = 0; j < circuit_race_count; j++) {
            NAT_AT(racer->races, j) = 6;
            NAT_AT(racer->points, j) = 0;
        }
    }
    for (i = 0; i < 6; i++)
        order[i] = i;
    for (i = 0; i < 5; i++) {
        for (k = i + 1; k < 6; k++) {
            if (gShadowTextureId[order[i]].h2 < gShadowTextureId[order[k]].h2) {
                t = order[i];
                order[i] = order[k];
                order[k] = t;
            }
        }
    }
    for (i = 0; i < 6; i++)
        gShadowTextureId[order[i]].place = (u8)i;
}

/* circuit_session_rebuild @ 0x800F34D8: the profile of the current player slot */
void circuit_session_rebuild(void)
{
    ProfileView view;

    pp_circuit_session_rebuild(current_player < 4 ? nat_profile_view_of(&view, players[current_player].profile) : NULL);
}
