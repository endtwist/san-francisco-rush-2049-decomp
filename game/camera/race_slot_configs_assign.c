/*
 * race_slot_configs_assign — assigns the cars to the six race slots.
 *
 * Works out the number of extra cars (the s16 at 0x80142724 limited to 6 minus
 * the player count, 0 in modes 4, 5 and 6) and stores the total in 0x801543CA.
 * For each of the six 8-byte slot configs at 0x80153E88 it sets the car
 * selection (+5), flags (+6, 176 for filled slots) and kind (+7: 6 for a human
 * player, 0 for a computer car, 7 for an empty slot) and the track type (+0).
 * In mode 3 with an existing selection list it reuses the order, otherwise
 * computer cars take sequential or random unused selections. rand is the game's
 * linear congruential generator (0x8011735C) and frand scales it by a range.
 *
 * Native: the slot configs are slots[] (SlotStatus: track, selection_5, flags_6_, kind_7), the slot count nslots, the place
 * table gShadowTextureId[].place and the seed seed.state. The s16 at 0x80142724 (the extra-car count of the options) lies over two
 * blocks of the model, the high byte unk_801426A1.unk_83 and the low byte old_tracks[7].track1_0: read as the word they form (PUNNING).
 * Indices are asserted against the real table lengths (slots 14, places 6).
 *
 * ROM: 0x800FAF6C (712 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

static s32 rand_next(void);
static f32 frand(f32 range);
void race_slot_configs_assign(void);

/* rand @ 0x8008B2B4 */
static s32 rand_next(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return (seed.state >> 16) & 32767;
}

static f32 frand(f32 range)
{
    return ((f32)rand_next() * range) / 32768.0f;
}

/* race_slot_configs_assign @ 0x800FAF6C */
void race_slot_configs_assign(void)
{
    s32 extra;
    s32 slot;
    s32 prior;
    u8 next = 0;

    extra = extra_cars;      /* the extra-cars halfword at 0x80142724 (the two bytes after the seventh option record) */
    if (6 - num_humans < extra)
        extra = 6 - num_humans;
    switch (game_mode) {
    case 4:
    case 5:
    case 6:
        extra = 0;
        break;
    }
    track_state_block.nslots = (s16)(num_humans + extra);

    for (slot = 0; slot < 6; slot++) {
        SlotStatus *config = &slots[NAT_IDX(slot, 14)];

        if (game_mode == 3 && slot < track_state_block.nslots && circuit.race_index > 0) {
            config->start_place = gShadowTextureId[NAT_IDX(slot == 0 ? (s32)current_player : (slot == 1 ? current_player ^ 1 : slot), 6)].place;
            config->flags_6_ = 176;
            if (slot < num_humans)
                config->kind = 6;
            else
                config->kind = 0;
        } else if (slot < num_humans) {
            config->start_place = (u8)extra++;
            config->kind = 6;
            config->flags_6_ = 176;
        } else if (slot < track_state_block.nslots) {
            if (game_mode == 3) {
                do {
                    config->start_place = pp_f2i_u8(frand((f32)track_state_block.nslots));
                    for (prior = 0; prior < slot; prior++) {
                        if (config->start_place == slots[prior].start_place)
                            break;
                    }
                } while (prior != slot);
            } else {
                config->start_place = next++;
            }
            config->kind = 0;
            config->flags_6_ = 176;
        } else {
            config->kind = 7;
            config->flags_6_ = 0;
        }
        config->track = track_index;
    }
}

PPRet pp_thunk_race_slot_configs_assign(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_slot_configs_assign();
    return r;
}
const PPPortInfo pp_info_race_slot_configs_assign = { "race_slot_configs_assign", 0x800FAF6Cu, "", 'v', 32, pp_thunk_race_slot_configs_assign, 'g' };
