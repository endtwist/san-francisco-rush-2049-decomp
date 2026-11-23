/*
 * stunt_detect_roll — detects a roll (rotation about the car's z axis) and awards type 2 or 3.
 *
 * Same method as stunt_detect_flip but for the z axis (detector flag 32): it starts when
 * the z-axis angular rate is the largest while airborne, accumulates the three rates,
 * and when the z total is within the window around a turn awards right roll (type 3)
 * for a positive total or left roll (type 2) for a negative one. The file holds a
 * private copy of stunt_award (ROM stunt_award).
 *
 * ROM: 0x800C2944 (668 bytes)  stunt_detect_roll
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is nat_stunt_award (native/nat_stunt.h, shared by the converted detector files); the word read as stunt_tricks[6].endo_start is scene_misc_state.z_rate_reversed.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_detect_roll(s32 idx);

/* stunt_detect_roll @ 0x800C2944. `tricks6_endo_start` is the word the original source reads as stunt_tricks[6].endo_start (0x80156CE4: past the
 * four detector records; the state model holds it as scene_misc_state.z_rate_reversed). */
void pp_stunt_detect_roll(s32 idx)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, idx);
    CarData *c = &NAT_AT(game_car, idx);
    s32 fl = p->flags;
    f32 axis[3];

    if (fl & 32) {
        if (scene_misc_state.z_rate_reversed != 0 || g_mode_addr >= 3) {
            p->flags = fl & ~32;
        } else {
            p->roll_acc_x = p->roll_acc_x + c->vx;
            p->roll_acc_y = p->roll_acc_y + c->vy;
            p->roll_acc_z = p->roll_acc_z + c->vz;
        }
        axis[0] = fabsf(p->roll_acc_x);
        axis[1] = fabsf(p->roll_acc_y);
        axis[2] = fabsf(p->roll_acc_z);
        if (stunt_roll.off_axis_limit_x < axis[0] || stunt_roll.off_axis_limit_y < axis[1]) {
            p->flags = p->flags & ~32;
            return;
        }
        if ((stunt_roll.window_min < axis[2] && axis[2] < stunt_roll.window_max)
            || ((scene_misc_state.z_rate_reversed != 0 || g_mode_addr > 0 || (c->flags & 1048576)) && stunt_roll.assist_min < axis[2])) {
            p->flags = p->flags & ~128;
            if (p->roll_acc_z > 0.0f) {
                nat_stunt_award(idx, 3);
                p->roll_acc_z = p->roll_acc_z + stunt_roll.turn_adjust_pos;
            } else {
                nat_stunt_award(idx, 2);
                p->roll_acc_z = p->roll_acc_z + stunt_roll.turn_adjust_neg;
            }
            p->roll_acc_y = 0.0f;
            p->roll_acc_x = 0.0f;
        }
    } else if (airborne != 0 && rates.y_rate < rates.z_rate && rates.x_rate < rates.z_rate) {
        p->flags = fl | 32;
        p->roll_acc_x = c->vx;
        p->roll_acc_y = c->vy;
        p->roll_acc_z = c->vz;
    }
}
