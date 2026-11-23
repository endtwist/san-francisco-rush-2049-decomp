/*
 * stunt_detect_flip — detects a flip (rotation about the car's x axis) and awards type 0 or 1.
 *
 * While the car is airborne and the x-axis angular rate is larger than the y and z rates
 * it starts tracking (detector flag 64): each frame it adds the car's angular rates to
 * the player's accumulated x, y and z totals. Tracking is cancelled when the y or z total
 * becomes too large or the car lands. When the x total is within the window around a
 * turn it awards back flip (type 0) when the x total is positive and front flip (type 1)
 * when it is negative, subtracts a turn from the x total, zeros y and z and clears
 * flag 128. The file holds a private copy of stunt_award (ROM stunt_award).
 *
 * ROM: 0x800C2430 (660 bytes)  stunt_detect_flip
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is nat_stunt_award (native/nat_stunt.h, shared by the converted detector files); the word read as stunt_tricks[4].flags is gfx_stunt_map_misc.x_rate_reversed.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_detect_flip(s32 idx);

/* stunt_detect_flip @ 0x800C2430 */
void pp_stunt_detect_flip(s32 idx)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, idx);
    CarData *c = &NAT_AT(game_car, idx);
    s32 fl = p->flags;
    f32 axis[3];

    if (fl & 64) {
        if (gfx_stunt_map_misc.x_rate_reversed != 0 || g_mode_addr >= 3) {
            p->flags = fl & ~64;
        } else {
            p->flip_acc_x = p->flip_acc_x + c->vx;
            p->flip_acc_y = p->flip_acc_y + c->vy;
            p->flip_acc_z = p->flip_acc_z + c->vz;
        }
        axis[0] = fabsf(p->flip_acc_x);
        axis[1] = fabsf(p->flip_acc_y);
        axis[2] = fabsf(p->flip_acc_z);
        if (stunt_flip.off_axis_limit < axis[1] || stunt_flip.off_axis_limit < axis[2]) {
            p->flags = p->flags & ~64;
            return;
        }
        if ((stunt_flip.window_min < axis[0] && axis[0] < stunt_flip.window_max)
            || ((gfx_stunt_map_misc.x_rate_reversed != 0 || g_mode_addr > 0 || (c->flags & 1048576)) && stunt_flip.assist_min < axis[0])) {
            p->flags = p->flags & ~128;
            if (p->flip_acc_x > 0.0f) {
                nat_stunt_award(idx, 0);
                p->flip_acc_x = p->flip_acc_x + stunt_flip.turn_adjust_pos;
            } else {
                nat_stunt_award(idx, 1);
                p->flip_acc_x = p->flip_acc_x + stunt_flip.turn_adjust_neg;
            }
            p->flip_acc_z = 0.0f;
            p->flip_acc_y = 0.0f;
        }
    } else if (airborne != 0 && rates.y_rate < rates.x_rate && rates.z_rate < rates.x_rate) {
        p->flags = fl | 64;
        p->flip_acc_x = c->vx;
        p->flip_acc_y = c->vy;
        p->flip_acc_z = c->vz;
    }
}
