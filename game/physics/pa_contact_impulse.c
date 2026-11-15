/* gamecore/physics/pa_contact_impulse.c — 0x800BCEE4 (412 bytes): builds a
 * wheel contact frame and moves a point into it; called 4x by phase B
 * 0x800E23A4 (docs/067). Was "contact_impulse" (a GC_STUB); the generated
 * port carries the misattributed name camera_collision_avoid.
 *
 * Args (o32): a0 origin, a1 u, a2 v, a3 angle (float in a3),
 *             sp+0x10 basis B, sp+0x14 src frame S, sp+0x18 out frame O,
 *             sp+0x1C out point P.
 *   t = origin + v x u   (t.x = v.y*u.z - u.y*v.z, t.y = v.z*u.x - u.z*v.x,
 *                         t.z = v.x*u.y - u.x*v.y)
 *   O.row1 = Bᵀ·S.row1 (0x800A61B0)
 *   O.row0 = (cos a, 0, -sin a)        (libultra cosf/sinf 0x800088F0/0x80008730)
 *   O.row2 = O.row0 x O.row1 ; O.row0 = O.row1 x O.row2
 *   P = Oᵀ·t (0x800A61B0) */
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
    pp_call_v(0x800A61B0u, "iii", "mat3t_mul_vec3", 3, pp_ai(src + 12), pp_ai(out + 12), pp_ai(basis));
    STF(out + 0, pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle)));
    STF(out + 4, 0.0f);
    STF(out + 8, -pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle)));
    cross_into(out + 24, out + 0, out + 12);
    cross_into(out + 0, out + 12, out + 24);
    pp_call_v(0x800A61B0u, "iii", "mat3t_mul_vec3", 3, pp_ai(fp), pp_ai(point), pp_ai(out));
}
