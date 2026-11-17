/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_vibration_test
 *   ROM addr : 0x800CFE74   size: 408 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_vibration_test.c (byte-matched; lock src/blob/menu_vibration_test.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/menu_vibration_test.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_vibration_test(u32 q, u32 uvs);

/* menu_vibration_test @ 0x800CFE74: mechanically ported by port.py */
void pp_menu_vibration_test(u32 q, u32 uvs)
{
    {
        f32 Nq;
        f32 q1;
        f32 q2;
        f32 q3;
        f32 q4;
        f32 q11;
        f32 q22;
        f32 q33;
        f32 q44;
        f32 q12;
        f32 q13;
        f32 q14;
        f32 q23;
        f32 q24;
        f32 q34;
        f32 s;
        q1 = pp_ld_f32(q + 0 * 4u);
        q2 = pp_ld_f32(q + 1 * 4u);
        q3 = pp_ld_f32(q + 2 * 4u);
        q4 = pp_ld_f32(q + 3 * 4u);
        q11 = q1 * q1;
        q22 = q2 * q2;
        q33 = q3 * q3;
        q44 = q4 * q4;
        q14 = q1 * q4;
        q13 = q1 * q3;
        q12 = q1 * q2;
        q24 = q2 * q4;
        q23 = q2 * q3;
        q34 = q3 * q4;
        Nq = ((q11 + q22) + q33) + q44;
        s = Nq > 0.0f ? 1.0f / Nq : 0.0f;
        pp_st_f32(uvs + 0 * 12u + 0 * 4u, s * (((q11 + q22) - q33) - q44));
        pp_st_f32(uvs + 0 * 12u + 1 * 4u, s * ((f32)2 * (q23 - q14)));
        pp_st_f32(uvs + 0 * 12u + 2 * 4u, s * ((f32)2 * (q24 + q13)));
        pp_st_f32(uvs + 1 * 12u + 0 * 4u, s * ((f32)2 * (q23 + q14)));
        pp_st_f32(uvs + 1 * 12u + 1 * 4u, s * (((q11 - q22) + q33) - q44));
        pp_st_f32(uvs + 1 * 12u + 2 * 4u, s * ((f32)2 * (q34 - q12)));
        pp_st_f32(uvs + 2 * 12u + 0 * 4u, s * ((f32)2 * (q24 - q13)));
        pp_st_f32(uvs + 2 * 12u + 1 * 4u, s * ((f32)2 * (q34 + q12)));
        pp_st_f32(uvs + 2 * 12u + 2 * 4u, s * (((q11 - q22) - q33) + q44));
    }
}

PPRet pp_thunk_menu_vibration_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_vibration_test(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_menu_vibration_test = { "menu_vibration_test", 0x800CFE74u, "ii", 'v', 32, pp_thunk_menu_vibration_test, 'g' };
