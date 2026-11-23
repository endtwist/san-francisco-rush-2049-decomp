/*
 * wheel_surface_flags_update — per-car wheel effect levels and their flag bits.
 *
 * index is the car. From the four per-wheel surface codes (car+0x61C) it sets
 * or clears flag bits in the effect flags (+0x7D4) for wheels on surface 1.
 * For each of four force channels it takes the larger absolute force of a pair
 * of wheel values, runs it through a five-point curve (table at 0x80120EEC,
 * 28 bytes per channel; thresholds scaled by params +0x20, or 3.0 in
 * battle mode) to get a level 0..1 stored at +0x7F8 + 4 * channel, and sets
 * the channel's two flag bits when the level passes the curve's first and
 * second thresholds. With no force the level falls by 0.125 a step and the
 * bits clear at zero. All levels and bits are cleared when a rear wheel
 * is on surface 8 or 2, or 0x8013FECB is set.
 *
 * Native: the car is cars[index] (wheel codes sviscode[3] + sviscode_3, levels level_vj_level + wheel_b..d, flags, the tire members tire0..3_
 * sideforce / traction, params->scale); the flag-bit tables are effect_flag_second / ECC / EDC and the curves surface_curves[] (SurfaceCurve, spec:
 * five s32 thresholds, first and second float thresholds). The segment search never leaves the five thresholds (the sample is clamped to the last one).
 *
 * ROM: 0x800E7FA0 (1244 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

/* the four wheel codes (u16 at +0x61C) and the four level floats (+0x7F8) of a car are consecutive members */
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 6, "the wheel codes are not four consecutive u16");
_Static_assert(offsetof(Car, wheel_b) == offsetof(Car, level_vj_level) + 4 && offsetof(Car, wheel_c) == offsetof(Car, level_vj_level) + 8 &&
               offsetof(Car, wheel_d) == offsetof(Car, level_vj_level) + 12, "the effect levels are not four consecutive floats");

void wheel_surface_flags_update(s16 index);

/* wheel_surface_flags_update @ 0x800E7FA0 */
void wheel_surface_flags_update(s16 index)
{
    Car *car = &cars[NAT_IDX(index, 6)];
    const u16 *wheel = car->sviscode;       /* four codes, the fourth is sviscode_3 */
    f32 *level = &car->level_vj_level;      /* four levels */
    s32 blocked;
    s32 alternate;
    s32 i;
    s32 sample;
    s32 segment;
    f32 f;
    f32 magnitude;
    f32 scale;
    const SurfaceCurve *curve;

    blocked = wheel[1] == 8 || wheel[2] == 8;
    alternate = wheel[1] == 2 || wheel[2] == 2;
    for (i = 0; i < 4; i++) {
        if (wheel[i] == 1)
            car->flags = car->flags | wheel_surface1_flag[i];
        else
            car->flags = car->flags & ~(effect_flag_first[i] | wheel_surface1_flag[i]);
    }
    if (blocked || alternate || race_over.flag != 0) {
        for (i = 0; i < 4; i++) {
            level[i] = 0.0f;
            car->flags = car->flags & ~(effect_flag_first[i] | effect_flag_second[i]);
        }
    } else {
        curve = &surface_curves[0];
        for (i = 0; i < 4; i++, curve++) {
            switch (i) {
            case 0:
                if (fabsf(car->tire1_sideforce) > fabsf(car->tire3_sideforce))
                    sample = pp_f2i_s32(fabsf(car->tire1_sideforce));
                else
                    sample = pp_f2i_s32(fabsf(car->tire3_sideforce));
                break;
            case 1:
                if (fabsf(car->tire0_sideforce) > fabsf(car->tire2_sideforce))
                    sample = pp_f2i_s32(fabsf(car->tire0_sideforce));
                else
                    sample = pp_f2i_s32(fabsf(car->tire2_sideforce));
                break;
            case 2:
                if (fabsf(car->tire0_traction) > fabsf(car->tire1_traction))
                    sample = pp_f2i_s32(fabsf(car->tire0_traction));
                else
                    sample = pp_f2i_s32(fabsf(car->tire1_traction));
                break;
            case 3:
                sample = pp_f2i_s32(fabsf(car->tire2_traction) + fabsf(car->tire3_traction));
                break;
            }
            magnitude = (f32)sample;
            if (game_mode == 6)
                scale = 3.0f;
            else
                scale = car->params->scale;
            if ((f32)curve->level[0] * scale <= magnitude) {
                if (curve->level[4] < sample)
                    sample = curve->level[4];
                for (segment = 0; segment < 4; segment++) {
                    if (curve->level[NAT_IDX(segment + 1, 5)] >= sample)
                        break;
                }
                f = ((f32)(sample - curve->level[segment]) / (f32)(curve->level[segment + 1] - curve->level[segment]) + (f32)segment) * 0.25f;
                level[i] = f;
                if (curve->first < f)
                    car->flags = car->flags | effect_flag_first[i];
                if (curve->second < level[i])
                    car->flags = car->flags | effect_flag_second[i];
            } else if (level[i] != 0.0f) {
                if (curve->first < level[i])
                    car->flags = car->flags | effect_flag_first[i];
                if (curve->second < level[i])
                    car->flags = car->flags | effect_flag_second[i];
                level[i] = level[i] - 0.125f;
                if (level[i] <= 0.0f) {
                    level[i] = 0.0f;
                    car->flags = car->flags & ~(effect_flag_first[i] | effect_flag_second[i]);
                }
            }
        }
    }
}

PPRet pp_thunk_wheel_surface_flags_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    wheel_surface_flags_update((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_wheel_surface_flags_update = { "wheel_surface_flags_update", 0x800E7FA0u, "i", 'v', 32, pp_thunk_wheel_surface_flags_update, 'g' };
