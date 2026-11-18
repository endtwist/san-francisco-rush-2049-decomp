/*
 * munge_gLink_data — builds the active car lists from the slot table.
 *
 * Reads the slot table at 0x80153E88 and builds the active car list from each
 * slot's control, drone type, in-game flag, model slot and place, then the human,
 * drone and own-drone lists. The field order matches the arcade munge_gLink_data.
 *
 * ROM: 0x800EC914 (596 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "race/native_bound.h"

void pp_munge_gLink_data(void);

/* 0x80152768 is a s16 count in the game, the model keeps the word as s32: the s16 is its upper half (big-endian word). */
static s16 hi16_get(s32 word)
{
    return (s16)((u32)word >> 16);
}

static void hi16_set(s32 *word, s16 v)
{
    *word = (s32)(((u32)*word & 0xFFFFu) | ((u32)(u16)v << 16));
}

void pp_munge_gLink_data(void)
{
    s32 i;
    s32 index;
    s32 j;
    num_cars = 0;
    for (i = 0; i < track_801527A4.nslots; i++) {
        Car *m = &cars[nb_idx(i, 6)];
        CarData *gc = &game_car[i];
        m->s7CA = (s16)(slots[nb_idx(i, 14)].kind_7 == 0);
        m->kind = 0;
        m->in_game_7C8 = (s16)((slots[i].flags_6_ & 128) != 0);
        if (m->in_game_7C8) {
            s8 old = num_cars;
            num_cars = (s8)(old + 1);
            cars[nb_idx(old, 6)].slot_7C6 = (s16)i;
            gc->pl_car = (s8)i;
            gc->place_EE = slots[i].selection_5;
            m->kind = (s8)(slots[i].kind_7 < 6 ? 1 : 2);
        }
    }
    for (i = track_801527A4.nslots; i < 6; i++) {
        Car *m = &cars[nb_idx(i, 6)];
        m->s7CA = (s16)(slots[nb_idx(i, 14)].kind_7 == 0);
        m->kind = 0;
        m->in_game_7C8 = 0;
    }
    ai_count = 0;
    j = ai_count;
    hi16_set(&rr_count, (s16)j);
    local_player_count = (s16)j;
    for (i = 0; i < num_cars; i++) {
        index = cars[nb_idx(i, 6)].slot_7C6;
        if (cars[nb_idx(index, 6)].kind == 2) {
            j = local_player_count;
            arr_80143A40[nb_idx(j, 7)] = (s16)index;
            local_player_count = (s16)(j + 1);
        } else {
            j = hi16_get(rr_count);
            rr_list[nb_idx(j, 8)] = (s16)index;
            hi16_set(&rr_count, (s16)(j + 1));
            if (cars[index].s7CA) {
                s16 old = ai_count;
                ai_count = (s16)(old + 1);
                ai_list[nb_idx(old, 8)].car_index_0 = (s16)index;
            }
        }
    }
    framecount = 0;
}

PPRet pp_thunk_munge_gLink_data(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_munge_gLink_data();
    return r;
}
const PPPortInfo pp_info_munge_gLink_data = { "munge_gLink_data", 0x800EC914u, "", 'v', 32, pp_thunk_munge_gLink_data, 'g' };
