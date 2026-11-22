/*
 * wheel_contact_frame_build — builds a wheel's contact frame and a point in it.
 *
 * Takes an origin, two vectors u and v, an angle, a basis, a source frame, an output
 * frame and an output point. t = origin + v x u. Output row 1 is the source frame's
 * row 1 taken into the basis' frame; row 0 is (cos a, 0, -sin a); row 2 = row 0 x
 * row 1 and row 0 = row 1 x row 2 re-orthogonalise it. The output point is t
 * expressed in the output frame. Called four times by phase B.
 *
 * ROM: 0x800BCEE4 (412 bytes)
 *
 * Native: the vectors are float[3], the frames float[9] (rows of three); the sine and cosine are the ROM's (nat_rom_sinf, nat_rom_cosf of helpers.c).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "physics/physai.h"
#include "rom_calls.h"
#undef wheel_contact_frame_build   /* rom_calls.h: the registry call macro of this function */
#undef mat3_mul_vec3

void (mat3_mul_vec3)(const f32 *vec, f32 *out, const f32 *mat);
float nat_rom_sinf(float x);
float nat_rom_cosf(float x);

static void cross_into(f32 *dst, const f32 *a, const f32 *b)  /* dst = a x b, ROM operand order */
{
    dst[0] = a[1] * b[2] - b[1] * a[2];
    dst[1] = a[2] * b[0] - b[2] * a[0];
    dst[2] = a[0] * b[1] - b[0] * a[1];
}

/* wheel_contact_frame_build @ 0x800BCEE4 */
void wheel_contact_frame_build(const f32 *origin, const f32 *u, const f32 *v, f32 angle, const f32 *basis, const f32 *src, f32 *out, f32 *point)
{
    f32 t[3];   /* the contact point in the car frame */
    s32 k;

    cross_into(t, v, u);
    for (k = 0; k < 3; k++)
        t[k] = origin[k] + t[k];
    (mat3_mul_vec3)(src + 3, out + 3, basis);
    out[0] = nat_rom_cosf(angle);
    out[1] = 0.0f;
    out[2] = -nat_rom_sinf(angle);
    cross_into(out + 6, out + 0, out + 3);
    cross_into(out + 0, out + 3, out + 6);
    (mat3_mul_vec3)(t, point, out);
}

PPRet pp_thunk_wheel_contact_frame_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 origin[3], u[3], v[3], basis[9], src[9], out[9], point[3];

    nat_ld_f32v(a[0].v.i, origin, 3);
    nat_ld_f32v(a[1].v.i, u, 3);
    nat_ld_f32v(a[2].v.i, v, 3);
    nat_ld_f32v(a[4].v.i, basis, 9);
    nat_ld_f32v(a[5].v.i, src, 9);
    nat_ld_f32v(a[6].v.i, out, 9);
    nat_ld_f32v(a[7].v.i, point, 3);
    wheel_contact_frame_build(origin, u, v, a[3].v.f, basis, src, out, point);
    nat_st_f32v(a[6].v.i, out, 9);
    nat_st_f32v(a[7].v.i, point, 3);
    return r;
}
const PPPortInfo pp_info_wheel_contact_frame_build = { "wheel_contact_frame_build", 0x800BCEE4u, "iiifiiii", 'v', 32, pp_thunk_wheel_contact_frame_build, 'h' };
