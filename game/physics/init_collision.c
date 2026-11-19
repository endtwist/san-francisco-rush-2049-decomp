/*
 * init_collision — clears a car's collision accumulators at race start.
 *
 * Takes the car. Zeroes the five float vectors at car+292, +328, +340, +352 and
 * +364 and the four 12-byte vectors at car+196, and points each of the four
 * per-wheel grid-cell words at car+928 (0x3A0) back at the track grid base
 * (word at 0x80124EEC) so the next collision lookup starts from the root.
 * Called by initialize.
 *
 * Native: the car is a Car. The five vectors are CENTERFORCE_*, peak_body_force_0/1_* and peak_center_force_0/1_*, the four
 * 12-byte vectors BODYFORCE_0..3_*; the four cell words are unk_3A0..unk_3AC (spec `field`: they hold the grid-root address
 * word g_grid_base, copied as the word it is until the model types it as a pointer).
 *
 * ROM: 0x800D0810 (132 bytes)
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

/* each vector is three consecutive floats of the car */
#define VEC3_AT(n) _Static_assert(offsetof(Car, n##_y) == offsetof(Car, n##_x) + 4 && offsetof(Car, n##_z) == offsetof(Car, n##_x) + 8, #n " is not three consecutive floats")
VEC3_AT(CENTERFORCE);
VEC3_AT(peak_body_force_0);
VEC3_AT(peak_body_force_1);
VEC3_AT(peak_center_force_0);
VEC3_AT(peak_center_force_1);
_Static_assert(offsetof(Car, BODYFORCE_0_y_C8) == offsetof(Car, BODYFORCE_0_x) + 4 && offsetof(Car, BODYFORCE_0_z) == offsetof(Car, BODYFORCE_0_x) + 8, "BODYFORCE_0");
_Static_assert(offsetof(Car, BODYFORCE_1_y) == offsetof(Car, BODYFORCE_1_x_D0) + 4 && offsetof(Car, BODYFORCE_1_z_D8) == offsetof(Car, BODYFORCE_1_x_D0) + 8, "BODYFORCE_1");
_Static_assert(offsetof(Car, BODYFORCE_2_y_E0) == offsetof(Car, BODYFORCE_2_x) + 4 && offsetof(Car, BODYFORCE_2_z) == offsetof(Car, BODYFORCE_2_x) + 8, "BODYFORCE_2");
_Static_assert(offsetof(Car, BODYFORCE_3_y) == offsetof(Car, BODYFORCE_3_x_E8) + 4 && offsetof(Car, BODYFORCE_3_z_F0) == offsetof(Car, BODYFORCE_3_x_E8) + 8, "BODYFORCE_3");

void init_collision(Car *p);

/* init_collision @ 0x800D0810 */
void init_collision(Car *p)
{
    f32 *const vec[5] = { &p->CENTERFORCE_x, &p->peak_body_force_0_x, &p->peak_body_force_1_x, &p->peak_center_force_0_x,
                          &p->peak_center_force_1_x };
    f32 *const body[4] = { &p->BODYFORCE_0_x, &p->BODYFORCE_1_x_D0, &p->BODYFORCE_2_x, &p->BODYFORCE_3_x_E8 };
    u32 *const cell[4] = { &p->unk_3A0, &p->unk_3A4, &p->unk_3A8, &p->unk_3AC };
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 5; j++)
            vec[NAT_IDX(j, 5)][NAT_IDX(i, 3)] = 0.0f;
    }
    for (i = 0; i < 4; i++) {
        cell[NAT_IDX(i, 4)][0] = g_grid_base;
        for (j = 0; j < 3; j++)
            body[i][NAT_IDX(j, 3)] = 0.0f;
    }
}

PPRet pp_thunk_init_collision(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    init_collision((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_init_collision = { "init_collision", 0x800D0810u, "i", 'v', 32, pp_thunk_init_collision, 'g' };
