/*
 * phys_phase_a_tail — car-vs-car contact test at the end of phase A.
 *
 * Also called by the sim step for cars not stepped this tick. Returns at once if
 * the lock byte (tail_lock) is set and game_mode is not 1, if the car's done_a flag (+0x7EA) is 0, or
 * if game_mode is 2. Otherwise, for every later car in the six-car array that has
 * in_game_7C8 and done_a set, and whose bounding spheres (colrad) overlap, it takes each of the
 * four body corners of this car (BODYR) into the other car's frame and tests the corner with PointInBody;
 * the first corner inside calls setFBCollisionForce and ends the test. The same is then tried with
 * the roles swapped. The 5.0 is the height limit of the body test.
 *
 * ROM: 0x800CED3C (816 bytes)
 * Native: takes the car; the later cars are the following elements of `cars`. The body corners (BODYR), the world positions (reckonRWR) and the
 * matrices (reckon_UV) are runs of consecutive floats of the record (checked below). The three vector callees, PointInBody and
 * setFBCollisionForce are the native functions, called directly with the locals of the original's frame (the offset vector d, the corner in the
 * other frame q and the corner in world space p).
 *
 * dc-direct: 0x800A61B0=math/mat3_mul_vec3.c, 0x8009E820=math/vec3_mul_mat3.c, 0x800CEC8C=physics/PointInBody.c, 0x800CE358=physics/setFBCollisionForce.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef PointInBody          /* the converted functions, called directly */
#undef mat3_mul_vec3
#undef vec3_mul_mat3

_Static_assert(offsetof(Car, BODYR_3_z_120) == offsetof(Car, BODYR_0_x) + 11 * sizeof(f32), "the body corners are not twelve consecutive floats");
_Static_assert(offsetof(Car, reckon_UV_22) == offsetof(Car, reckon_UV_00) + 8 * sizeof(f32), "reckon_UV is not nine consecutive floats");
_Static_assert(offsetof(Car, reckonRWR) + 3 * sizeof(f32) == offsetof(Car, reckon_UV_00), "reckonRWR is not followed by the matrix");

void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
s32 PointInBody(const Car *car, const f32 point[3], f32 ymax);
void pp_setFBCollisionForce(Car *m, Car *m1, Car *m2, const f32 *dir, const f32 *pos);
void phys_phase_a_tail(Car *car);

#define HEIGHT_LIMIT 5.0f   /* PointInBody's ymax */

/* the matrix of a car's reckoned orientation */
static const f32 *reckon_matrix(const Car *car) { return &car->reckon_UV_00; }
/* the four corners of a car's body box: [corner][x y z] */
static const f32 *body_corners(const Car *car) { return &car->BODYR_0_x; }

/* corner c of car a (in a's frame) taken into car b's frame -> q; nonzero when it lies inside b */
static s32 corner_hits(const Car *a, const Car *b, const f32 *corner, f32 *p, f32 *q)
{
    s32 k;

    vec3_mul_mat3(corner, p, reckon_matrix(a));
    for (k = 0; k < 3; k++)
        p[k] = a->reckonRWR[k] + p[k];
    for (k = 0; k < 3; k++)
        p[k] = p[k] - b->reckonRWR[k];
    mat3_mul_vec3(p, q, reckon_matrix(b));
    return PointInBody(b, q, HEIGHT_LIMIT) != 0;
}

/* phys_phase_a_tail @ 0x800CED3C */
void phys_phase_a_tail(Car *car)
{
    f32 d[3];      /* the frame's +0 */
    f32 p[3];      /* +12 */
    f32 q[3];      /* +24 */
    const Car *end = &cars[sizeof cars / sizeof cars[0]];
    Car *other;

    if (tail_lock && game_mode != 1)
        return;
    if (!car->done_a)
        return;
    if (game_mode == 2)
        return;
    for (other = car + 1; other < end; other++) {
        f32 dist2;
        f32 radii;
        s32 k;
        s32 corner;

        if (!other->in_game_7C8 || !other->done_a)
            continue;
        for (k = 0; k < 3; k++)
            d[k] = car->reckonRWR[k] - other->reckonRWR[k];
        dist2 = 0.0f;
        for (k = 0; k < 3; k++)
            dist2 = dist2 + d[k] * d[k];
        radii = car->colrad + other->colrad;
        if (dist2 > radii * radii)
            continue;
        for (corner = 0; corner < 4; corner++) {
            if (corner_hits(car, other, &body_corners(car)[3 * corner], p, q)) {
                pp_setFBCollisionForce(car, car, other, d, q);
                return;
            }
        }
        for (corner = 0; corner < 4; corner++) {
            if (corner_hits(other, car, &body_corners(other)[3 * corner], p, q)) {
                pp_setFBCollisionForce(car, other, car, d, q);
                return;
            }
        }
    }
}

PPRet pp_thunk_phys_phase_a_tail(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_a_tail((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_a_tail = { "phys_phase_a_tail", 0x800CED3Cu, "i", 'v', 32, pp_thunk_phys_phase_a_tail, 'h' };
