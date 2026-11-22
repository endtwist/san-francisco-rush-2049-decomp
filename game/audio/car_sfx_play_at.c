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
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"
#include "rom_calls.h"
u32 pp_snd_start_cmd(u32 index, u32 other, u32 value, u8 mode, f32 x, f32 y, f32 z);
#undef mat3_mul_vec3        /* rom_calls.h: the registry call; the converted function is called directly */

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode);

/* car_sfx_play_at @ 0x800FEA00: `position` is a world position (three floats), `slot` the car (game_car[slot]) */
s32 pp_car_sfx_play_at(s32 sound, s32 slot, const f32 *position, u8 mode)
{
    CarData *car;
    f32 offset[3];
    f32 local[3];
    f32 threshold;
    f32 magnitude_squared;
    f32 side_squared;
    f32 forward_squared;
    s32 direction;
    if (sfx_enable.unk_0 == 0)
        return -1;
    if (NAT_AT(slots, slot).kind_7 != 6)
        return -1;
    car = &NAT_AT(game_car, slot);
    offset[0] = position[0] - car->pos[0];
    offset[1] = position[1] - car->pos[1];
    offset[2] = position[2] - car->pos[2];
    mat3_mul_vec3(offset, local, car->matrix);
    forward_squared = local[2] * local[2];
    side_squared = local[0] * local[0];
    direction = 0;
    magnitude_squared = forward_squared + side_squared;
    if (magnitude_squared > 1.0f) {
        forward_squared = forward_squared * (f32)(local[2] >= 0.0f ? 1 : -1);
        side_squared = side_squared * (f32)(local[0] >= 0.0f ? 1 : -1);
        threshold = (0.924f * 0.924f) * magnitude_squared;
        if (threshold < side_squared)
            direction = 4;
        else if (side_squared < -threshold)
            direction = 8;
        if (threshold < forward_squared)
            direction = direction | 1;
        else if (forward_squared < -threshold)
            direction = direction | 2;
    }
    if (sound == 6)
        return pp_snd_start_cmd(sound, slot, 1, mode, 1.0f, 0.0f, 0.0f);
    return pp_snd_start_cmd(sound, slot, 1, mode, 1.0f, (f32)NAT_AT(arr_8011F020, direction), (f32)NAT_AT(arr_8011F040, direction));
}

PPRet pp_thunk_car_sfx_play_at(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 position[3];
    nat_f32_in(position, a[2].v.i, 3);
    r.i = (u32)pp_car_sfx_play_at((s32)a[0].v.i, (s32)a[1].v.i, position, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_car_sfx_play_at = { "car_sfx_play_at", 0x800FEA00u, "iiii", 'i', 32, pp_thunk_car_sfx_play_at, 'g' };
