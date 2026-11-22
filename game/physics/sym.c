/*
 * sym -- per-car physics step.
 *
 * Runs controls on the body, zeroes steer, clutch, brake and throttle when the crash flag or the car's
 * excluded-player state is set, then calls drivetrain, the body update at 0x800E2A64 and crash_detect. It sets
 * rpm from engine angular velocity (x 9.5493 x 0.9), moves the engine-bog state to 1 or 3 for a manual car held at
 * full throttle, and in mode 2 tracks the peak centre and body forces. Finally it saves the centre force as
 * lastforce and clears it.
 *
 * ROM: 0x800E3724 (600 bytes)
 *
 * dc-direct: 
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef sym   /* rom_calls.h names the callers' macro; this file defines the function */
#undef drivetrain
#undef car_physics_pipeline
#include <assert.h>

void controls(Car *car);
void sym(Car *car);
void drivetrain(Car *car);
void car_physics_pipeline(Car *car);
void crash_detect(Car *car);   /* crash/crash_detect.c */

void sym(Car *car)
{
    /* the x y z member runs of the car: centre force, body force of the four corners, the two peaks, last force, moment */
    f32 *center[3]     = { &car->CENTERFORCE_x, &car->CENTERFORCE_y, &car->CENTERFORCE_z };
    f32 *body[4][3]    = { { &car->BODYFORCE_0_x, &car->BODYFORCE_0_y_C8, &car->BODYFORCE_0_z },
                           { &car->BODYFORCE_1_x_D0, &car->BODYFORCE_1_y, &car->BODYFORCE_1_z_D8 },
                           { &car->BODYFORCE_2_x, &car->BODYFORCE_2_y_E0, &car->BODYFORCE_2_z },
                           { &car->BODYFORCE_3_x_E8, &car->BODYFORCE_3_y, &car->BODYFORCE_3_z_F0 } };
    f32 *peak_body[2][3]   = { { &car->peak_body_force_0_x, &car->peak_body_force_0_y, &car->peak_body_force_0_z },
                               { &car->peak_body_force_1_x, &car->peak_body_force_1_y, &car->peak_body_force_1_z } };
    f32 *peak_center[2][3] = { { &car->peak_center_force_0_x, &car->peak_center_force_0_y, &car->peak_center_force_0_z },
                               { &car->peak_center_force_1_x, &car->peak_center_force_1_y, &car->peak_center_force_1_z } };
    f32 *last[3]       = { &car->lastforce_x, &car->lastforce_y, &car->lastforce_z };
    f32 *moment[3]     = { &car->CENTERMOMENT_x, &car->CENTERMOMENT_y, &car->CENTERMOMENT_z };
    s32 i;
    s32 j;

    controls(car);
    assert(car->slot_7C6 >= 0 && car->slot_7C6 < 6);   /* game_car has 6 entries (audit rule R6) */
    if (car->enabled || game_car[car->slot_7C6].pl_excluded) {
        car->steerangle = 0.0f;
        car->clutch = 0.0f;
        car->brake_3D4 = 0.0f;
        car->throttle = 0.0f;
    }
    drivetrain(car);
    car_physics_pipeline(car);
    crash_detect(car);
    car->rpm = pp_f2i_s16((car->engangvel * 9.549305f) * 0.9f);
    if (car->autotrans == 0 && car->throttle > 0.5f && (car->rpm >= 0 ? (s32)car->rpm : -car->rpm) < 600) {
        if (car->bog_state == 0)
            car->bog_state = 1;
    } else {
        if (car->bog_state)
            car->bog_state = 3;
    }
    if (car->kind == 2) {
        for (i = 0; i < 3; i++) {
            if (*center[i] > *peak_center[0][i])
                *peak_center[0][i] = *center[i];
            if (*center[i] < *peak_center[1][i])
                *peak_center[1][i] = *center[i];
            for (j = 0; j < 4; j++) {
                if (*body[j][i] > *peak_body[0][i])
                    *peak_body[0][i] = *body[j][i];
                if (*body[j][i] < *peak_body[1][i])
                    *peak_body[1][i] = *body[j][i];
            }
        }
    }
    for (i = 0; i < 3; i++)
        *last[i] = *center[i];
    for (i = 0; i < 3; i++)
        *center[i] = 0.0f;
    for (i = 0; i < 3; i++)
        *moment[i] = 0.0f;
}

PPRet pp_thunk_sym(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    sym((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_sym = { "sym", 0x800E3724u, "i", 'v', 32, pp_thunk_sym, 'g' };
