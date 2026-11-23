/*
 * circuit_code_pack — records a circuit race result and levels the session up.
 *
 * `values` holds one result byte per racer (six, or four with more than one human). For a player other than player 0 the first two
 * bytes are swapped. The low three bits of each value go into that racer's nine-byte packed field of the session, at the 3-bit slot
 * of the current race index. The race time is added to the session score and the session length (races run) grows by one;
 * circuit_session_rebuild runs and the race index steps back by one. Once the length reaches the circuit's race count,
 * circuit_stats_add runs. In session mode 3 the session level rises by one when the player's best placing (the better of the two
 * humans' with two players) and the score gap between first and second place meet the level's threshold: a win by 20 or more below
 * level 5, a win by 6 or more below level 4, a top-2 place below level 3, a top-3 place below level 2, a top-4 place at level 0. It
 * ends by updating the checksum of the player's pak note block. Finding no first or second place among the six rankings is a fault.
 *
 * ROM: 0x800F45F8 (900 bytes)
 */
#include "native/nat_bounds.h"
#include "native/nat_profile_blk.h"
#include "modes/modes.h"

void pp_circuit_stats_add(void);
void pp_pak_note_block_checksum_update(const ProfileRef *handle);

void pp_circuit_code_pack(u8 *values, f32 time);

void pp_circuit_code_pack(u8 *values, f32 time)
{
    PlayerRec *player = &NAT_AT(players, current_player);
    ProfileBlock *data = pb_data(player->profile->object);
    s32 count;
    s32 i;
    s32 j;
    s32 bit;
    s32 best;
    s32 first = -1;
    s32 second = -1;
    s32 difference;
    u8 *length = pb_at(data, 1789, 1);
    u8 *level = pb_at(data, 1787, 1);

    count = 6 - (num_humans == 1 ? 0 : 2);
    if (current_player > 0) {
        values[0] = (u8)(values[0] ^ values[1]);
        values[1] = (u8)(values[1] ^ values[0]);
        values[0] = (u8)(values[0] ^ values[1]);
    }
    for (i = 0; i < count; i++) {
        bit = circuit.race_index * 3;
        for (j = 0; j < 3; j++) {
            u8 *packed = pb_at(data, 1800u + (u32)(i * 9 + (bit >> 3)), 1);

            *packed = (u8)((*packed & ~(1 << (bit & 7))) | ((values[i] & 1) << (bit & 7)));
            values[i] = (u8)(values[i] >> 1);
            bit++;
        }
    }
    pb_putf(pb_at(data, 1796, 4), pb_getf(pb_at(data, 1796, 4)) + time);
    *length = (u8)((s8)*length + 1);
    circuit_session_rebuild();
    circuit.race_index = (s8)(circuit.race_index - 1);
    if ((s8)*length >= circuit_race_count) {
        pp_circuit_stats_add();
    }
    if ((s8)*pb_at(data, 1788, 1) == 3) {
        if (num_humans == 1) {
            best = gShadowTextureId[0].place;
        } else {
            best = gShadowTextureId[0].place < gShadowTextureId[1].place ? (s32)gShadowTextureId[0].place : (s32)gShadowTextureId[1].place;
        }
        for (i = 0; i < 6; i++) {
            if (gShadowTextureId[i].place == 0) {
                first = i;
            } else if (gShadowTextureId[i].place == 1) {
                second = i;
            }
        }
        if (first < 0 || second < 0) {
            pp_fault("circuit_code_pack: no first or second place", 0);
        }
        difference = gShadowTextureId[first].h2 - gShadowTextureId[second].h2;
        if ((best == 0 && *level < 5 && difference >= 20) || (best == 0 && *level < 4 && difference >= 6) || (best < 2 && *level < 3) ||
            (best < 3 && *level < 2) || (best < 4 && *level <= 0)) {
            *level = (u8)(*level + 1);
        }
    }
    pp_pak_note_block_checksum_update((const ProfileRef *)player->profile);   /* default_car_t and ProfileRef are the one record of the profile handle */
}
