/*
 * stunt_detect_spin — detects a spin (rotation about the car's y axis) and awards type 4.
 *
 * Same method as stunt_detect_flip but for the y axis (detector flag 16): it starts
 * when the y-axis angular rate is the largest while airborne, accumulates the three
 * rates, and when the y total is within the window around a turn awards a spin
 * (type 4), then zeros the x and z totals and subtracts a turn from the y total.
 * The file holds a private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C26C4 (640 bytes)  stunt_detect_spin
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is nat_stunt_award (native/nat_stunt.h, shared by the converted detector files); the word read as stunt_tricks[4] +0x20 (0x80156BD8) is unk_80156B88.unk_50.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_detect_spin(s32 idx);

/* stunt_detect_spin @ 0x800C26C4 */
void pp_stunt_detect_spin(s32 idx)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, idx);
    CarData *c = &NAT_AT(game_car, idx);
    s32 fl = p->flags_0;
    f32 axis[3];

    if (fl & 16) {
        if (unk_80156B88.unk_50 != 0 || g_mode_addr >= 3) {
            p->flags_0 = fl & ~16;
        } else {
            p->spin_acc_x = p->spin_acc_x + c->vx;
            p->spin_acc_y = p->spin_acc_y + c->vy;
            p->unk_24 = p->unk_24 + c->vz;
        }
        axis[0] = fabsf(p->spin_acc_x);
        axis[1] = fabsf(p->spin_acc_y);
        axis[2] = fabsf(p->unk_24);
        if (stunt_spin.off_axis_limit < axis[0] || stunt_spin.off_axis_limit < axis[2]) {
            p->flags_0 = p->flags_0 & ~16;
            return;
        }
        if ((stunt_spin.window_min < axis[1] && axis[1] < stunt_spin.window_max)
            || ((unk_80156B88.unk_50 != 0 || g_mode_addr > 0 || (c->flags_E8 & 1048576)) && stunt_spin.assist_min < axis[1])) {
            f32 d;

            p->flags_0 = p->flags_0 & ~128;
            nat_stunt_award(idx, 4);
            d = p->spin_acc_y > 0.0f ? stunt_spin.turn_adjust_pos : stunt_spin.turn_adjust_neg;
            p->unk_24 = 0.0f;
            p->spin_acc_x = 0.0f;
            p->spin_acc_y = p->spin_acc_y + d;
        }
    } else if (airborne != 0 && rates.unk_0 < rates.y_rate && rates.z_rate < rates.y_rate) {
        p->flags_0 = fl | 16;
        p->spin_acc_x = c->vx;
        p->spin_acc_y = c->vy;
        p->unk_24 = c->vz;
    }
}

PPRet pp_thunk_stunt_detect_spin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_detect_spin((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_detect_spin = { "stunt_detect_spin", 0x800C26C4u, "i", 'v', 32, pp_thunk_stunt_detect_spin, 'g' };
