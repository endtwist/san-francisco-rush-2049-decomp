/*
 * circle_camera_around_car — camera view 5, orbits the car.
 *
 * Moves the camera on a circle of radius 15 around the car, using the cosine and sine of an angle driven by a timer.
 *
 * ROM: 0x800E9E2C (732 bytes)
 *
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "native/host.h"

void cam_view_follow(const CarData *object, const f32 *carpos, const f32 *matrix, const f32 *res);

/* The finish camera of a car circles it once every 6 seconds (on the race clock, or on the clock of
 * the moment the car finished once its controller byte is 2). */
void circle_camera_around_car(const CarData *object, const f32 *carpos, const f32 *matrix)
{
    s32 slot = object->view_slot;
    s8 car = object->pl_car;
    f32 offset[3];
    f32 ang;

    if (ARRAY_AT(finished, car).controller == 1 && ARRAY_AT(finish_cam, car).circle_clock + 10.0f < race_clock) {
        ARRAY_AT(finish_cam, car).circle_clock = race_clock;
        ARRAY_AT(finished, car).controller = 2;
    }
    if (ARRAY_AT(finished, car).controller == 2)
        ang = ((f32)pp_rem_u32(pp_f2i_u32(ARRAY_AT(finish_cam, car).circle_clock * 1000.0f), 6000) * (1.0f / 6000.0f)) * 6.2831855f;
    else
        ang = ((f32)pp_rem_u32(pp_f2i_u32(race_clock * 1000.0f), 6000) * (1.0f / 6000.0f)) * 6.2831855f;
    offset[0] = lib_rom_cosf(ang) * 15.0f;
    offset[1] = 10.0f;
    offset[2] = lib_rom_sinf(ang) * 15.0f;
    ARRAY_AT(rear_view_blend, slot).blend = 0.0f;
    cam_view_follow(object, carpos, matrix, offset);
}
