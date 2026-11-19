/*
 * stunt_detect_roll — detects a roll (rotation about the car's z axis) and awards type 2 or 3.
 *
 * Same method as stunt_detect_flip but for the z axis (detector flag 32): it starts when
 * the z-axis angular rate is the largest while airborne, accumulates the three rates,
 * and when the z total is within the window around a turn awards right roll (type 3)
 * for a positive total or left roll (type 2) for a negative one. The file holds a
 * private copy of stunt_award (ROM 0x800C1B60).
 *
 * ROM: 0x800C2944 (668 bytes)  stunt_detect_roll
 * ROM: 0x800C1B60 (1188 bytes)  stunt_award
 * Native: the stunt award of the private copy is nat_stunt_award (native/nat_stunt.h, shared by the converted detector files); the word read as stunt_tricks[6].endo_start is unk_80156CBC.unk_28.
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_stunt.h"

void pp_stunt_detect_roll(s32 idx);

/* stunt_detect_roll @ 0x800C2944. `tricks6_endo_start` is the word the original source reads as stunt_tricks[6].endo_start (0x80156CE4: past the
 * four detector records; the state model holds it as unk_80156CBC.unk_28). */
void pp_stunt_detect_roll(s32 idx)
{
    StuntTrick *p = &NAT_AT(stunt_tricks, idx);
    CarData *c = &NAT_AT(game_car, idx);
    s32 fl = p->flags_0;
    f32 axis[3];

    if (fl & 32) {
        if (unk_80156CBC.unk_28 != 0 || g_mode_addr >= 3) {
            p->flags_0 = fl & ~32;
        } else {
            p->unk_4 = p->unk_4 + c->vx;
            p->unk_8 = p->unk_8 + c->vy;
            p->unk_C = p->unk_C + c->vz;
        }
        axis[0] = fabsf(p->unk_4);
        axis[1] = fabsf(p->unk_8);
        axis[2] = fabsf(p->unk_C);
        if (stunt_roll.off_axis_limit_x < axis[0] || stunt_roll.off_axis_limit_y < axis[1]) {
            p->flags_0 = p->flags_0 & ~32;
            return;
        }
        if ((stunt_roll.window_min < axis[2] && axis[2] < stunt_roll.window_max)
            || ((unk_80156CBC.unk_28 != 0 || g_mode_addr > 0 || (c->flags_E8 & 1048576)) && stunt_roll.assist_min < axis[2])) {
            p->flags_0 = p->flags_0 & ~128;
            if (p->unk_C > 0.0f) {
                nat_stunt_award(idx, 3);
                p->unk_C = p->unk_C + stunt_roll.turn_adjust_pos;
            } else {
                nat_stunt_award(idx, 2);
                p->unk_C = p->unk_C + stunt_roll.turn_adjust_neg;
            }
            p->unk_8 = 0.0f;
            p->unk_4 = 0.0f;
        }
    } else if (airborne != 0 && rates.y_rate < rates.z_rate && rates.unk_0 < rates.z_rate) {
        p->flags_0 = fl | 32;
        p->unk_4 = c->vx;
        p->unk_8 = c->vy;
        p->unk_C = c->vz;
    }
}

PPRet pp_thunk_stunt_detect_roll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stunt_detect_roll((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stunt_detect_roll = { "stunt_detect_roll", 0x800C2944u, "i", 'v', 32, pp_thunk_stunt_detect_roll, 'g' };
