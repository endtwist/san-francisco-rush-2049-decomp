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
 */
#include "physics/physai.h"

static void cross_into(u32 dst, u32 a, u32 b)  /* dst = a x b, ROM operand order */
{
    STF(dst + 0, LDF(a + 4) * LDF(b + 8) - LDF(b + 4) * LDF(a + 8));
    STF(dst + 4, LDF(a + 8) * LDF(b + 0) - LDF(b + 8) * LDF(a + 0));
    STF(dst + 8, LDF(a + 0) * LDF(b + 4) - LDF(b + 0) * LDF(a + 4));
}

void phys_contact_impulse(u32 origin, u32 u, u32 v, f32 angle, u32 basis, u32 src, u32 out, u32 point)
{
    PP_FRAME(fp, 32);
    cross_into(fp, v, u);
    for (u32 k = 0; k < 3; k++) STF(fp + 4 * k, LDF(origin + 4 * k) + LDF(fp + 4 * k));
    pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(src + 12), pp_ai(out + 12), pp_ai(basis));
    STF(out + 0, pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle)));
    STF(out + 4, 0.0f);
    STF(out + 8, -pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle)));
    cross_into(out + 24, out + 0, out + 12);
    cross_into(out + 0, out + 12, out + 24);
    pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(fp), pp_ai(point), pp_ai(out));
}
