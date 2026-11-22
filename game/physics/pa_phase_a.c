/*
 * road (phase A of the car physics) — wheel and suspension pass.
 *
 * Zeroes the twelve body force floats, runs the wheel pre-pass, then for each wheel calls wheel_force with the tire world position to get the
 * road point. Compression suscomp[i] = tire compression tpcomp[i] - road y; wheel_gap[i] (the height) = -compression, the last value kept for
 * the air velocity; compression is clamped to [-3, 3] and the tire compression stored as max(0, compression). A negative compression marks the
 * wheel airborne (visual code 8 and road code 8). The air velocity airvel[i] is the height change times 1/dt (idt), clamped to [-40, 40].
 * Ends with the car-car contact test (phase A tail).
 *
 * ROM: 0x800CF06C (548 bytes)
 * Native: takes the car; wheel_force, wheel_pre_pass and the phase A tail are called directly (the road point is a local float[3]). The four wheel bases (36 bytes each from car+0x310) are the `wheel_basis` floats of the car
 * (heap_types.spec); the per-wheel arrays of the car record are runs of scalar members (checked below).
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef road   /* rom_calls.h: the registry call macro of this function */

#define RUN(first, last, n) (offsetof(Car, last) == offsetof(Car, first) + sizeof(f32) * ((n) - 1))
_Static_assert(RUN(BODYFORCE_0_x, BODYFORCE_3_z_F0, 12), "the body forces are not twelve consecutive floats");
_Static_assert(RUN(TIRERWR_0_x, TIRERWR_3_z_270, 12), "the tire world positions are not twelve consecutive floats");
_Static_assert(RUN(suscomp_0, suscomp_3, 4), "suscomp");
_Static_assert(RUN(tpcomp_0, tpcomp_3, 4), "tpcomp");
_Static_assert(RUN(airvel_0, airvel_3_608, 4), "airvel");
_Static_assert(offsetof(Car, roadcode_3_618) == offsetof(Car, roadcode_0_60C) + 3 * sizeof(s32), "roadcode");
_Static_assert(offsetof(Car, sviscode_3) == offsetof(Car, sviscode) + 3 * sizeof(u16), "sviscode");

void road(Car *car);
void phys_wheel_pre_pass(Car *car);
void phys_wheel_force(Car *car, const f32 *pos, f32 *out, s32 *code, f32 *basis, s32 wheel);
void phys_phase_a_tail(Car *car);

void road(Car *car)
{
    f32 *force = &car->BODYFORCE_0_x;
    f32 *tire = &car->TIRERWR_0_x;
    f32 *susp = &car->suscomp_0;
    f32 *tp = &car->tpcomp_0;
    f32 *air = &car->airvel_0;
    s32 *code = &car->roadcode_0_60C;
    u16 *vis = &car->sviscode[0];
    s32 i;

    for (i = 0; i < 12; i++)
        force[i] = 0.0f;
    phys_wheel_pre_pass(car);
    car->unk_648 = NULL;
    for (i = 0; i < 4; i++) {
        f32 last;
        f32 point[3] = { 0.0f, 0.0f, 0.0f };   /* the road point under the wheel */
        f32 road_y;
        f32 c;
        f32 *basis = &car->wheel_basis[9 * nat_idx(i, 4)];

        phys_wheel_force(car, &tire[3 * i], point, &code[i], basis, i);
        road_y = point[1];
        last = car->wheel_gap[i];
        susp[i] = tp[i] - road_y;
        car->wheel_gap[i] = -susp[i];
        if (susp[i] > 3.0f)
            susp[i] = 3.0f;
        else if (susp[i] < -3.0f)
            susp[i] = -3.0f;
        c = susp[i];
        tp[i] = c < 0.0f ? 0.0f : c;
        if (susp[i] < 0.0f) {
            vis[i] = 8;
            code[i] = 8;
        }
        air[i] = (car->wheel_gap[i] - last) * car->idt_638_;
        if (air[i] < -40.0f)
            air[i] = -40.0f;
        else if (air[i] > 40.0f)
            air[i] = 40.0f;
    }
    phys_phase_a_tail(car);
}

PPRet pp_thunk_road(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    road((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_road = { "road", 0x800CF06Cu, "i", 'v', 32, pp_thunk_road, 'h' };
