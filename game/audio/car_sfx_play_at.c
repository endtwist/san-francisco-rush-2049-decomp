/*
 * car_sfx_play_at — plays a sound at a world position relative to a local car
 * and returns its handle.
 *
 * Returns -1 when the sound flag 0x8010FFC0 is clear or the slot's kind byte
 * (0x80153E8F + slot*8) is not 6. Otherwise the offset from the car to the
 * position is rotated into the car's frame with mat3_mul_vec3. If the offset is
 * longer than 1, it counts as ahead (+1), behind (+2), right (+4) or left (+8)
 * only when within 22.5 degrees of that axis; otherwise direction stays 0. The
 * sound starts through snd_start_cmd; sound 6 gets no pan values, any other
 * gets the two s16 pan values at 0x8011F020 and 0x8011F040 indexed by direction.
 *
 * ROM: 0x800FEA00 (608 bytes)
 */
#include "pp_rt.h"

s32 pp_car_sfx_play_at(s32 sound, s32 slot, u32 position, u8 mode);

s32 pp_car_sfx_play_at(s32 sound, s32 slot, u32 position, u8 mode)
{
    PP_FRAME(_fp, 24);
    {
        u32 car = 0x80152818u + (u32)slot * 952u;
        f32 threshold;
        f32 magnitude_squared;
        f32 side_squared;
        f32 forward_squared;
        s32 direction;
        if (pp_ld_s8(0x8010FFC0u) == 0)
            {
                return -1;
            }
        if (pp_ld_u8(0x80153E8Fu + (u32)(slot * 8) * 1u) != 6)
            {
                return -1;
            }
        {
            pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(position + 0 * 4u) - pp_ld_f32(car + 8 /*GameCar.position*/ + 0 * 4u));
            pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(position + 1 * 4u) - pp_ld_f32(car + 8 /*GameCar.position*/ + 1 * 4u));
            pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(position + 2 * 4u) - pp_ld_f32(car + 8 /*GameCar.position*/ + 2 * 4u));
        }
        ;
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(car + 44 /*GameCar.matrix*/));
        forward_squared = pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(_fp + 0 + 2 * 4u);
        side_squared = pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(_fp + 0 + 0 * 4u);
        direction = 0;
        magnitude_squared = forward_squared + side_squared;
        if (magnitude_squared > 1.0f)
            {
                forward_squared = forward_squared * (f32)(pp_ld_f32(_fp + 0 + 2 * 4u) >= 0.0f ? 1 : -1);
                side_squared = side_squared * (f32)(pp_ld_f32(_fp + 0 + 0 * 4u) >= 0.0f ? 1 : -1);
                threshold = (0.924f * 0.924f) * magnitude_squared;
                if (threshold < side_squared)
                    {
                        direction = 4;
                    }
                else
                    if (side_squared < -threshold)
                        {
                            direction = 8;
                        }
                if (threshold < forward_squared)
                    {
                        direction = direction | 1;
                    }
                else
                    if (forward_squared < -threshold)
                        {
                            direction = direction | 2;
                        }
            }
        if (sound == 6)
            {
                return (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)sound), pp_ai((u32)slot), pp_ai(1), pp_ai(mode), pp_af(1.0f), pp_af(0.0f), pp_af(0.0f));
            }
        return (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)sound), pp_ai((u32)slot), pp_ai(1), pp_ai(mode), pp_af(1.0f), pp_af((f32)pp_ld_s16(0x8011F020u + (u32)direction * 2u)), pp_af((f32)pp_ld_s16(0x8011F040u + (u32)direction * 2u)));
    }
}

PPRet pp_thunk_car_sfx_play_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_car_sfx_play_at((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_car_sfx_play_at = { "car_sfx_play_at", 0x800FEA00u, "iiii", 'i', 32, pp_thunk_car_sfx_play_at, 'g' };
