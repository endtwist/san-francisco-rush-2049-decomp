/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : contact_impulse
 *   ROM addr : 0x800BCEE4   size: 412 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_collision_avoid.c (byte-matched; lock src/blob/camera_collision_avoid.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/contact_impulse.c (see docs/058). */
#include "pp_rt.h"

void pp_contact_impulse(u32 origin, u32 first, u32 second, f32 angle, u32 transform, u32 source, u32 output, u32 position);

/* contact_impulse @ 0x800BCEE4: mechanically ported by port.py */
void pp_contact_impulse(u32 origin, u32 first, u32 second, f32 angle, u32 transform, u32 source, u32 output, u32 position)
{
    PP_FRAME(_fp, 32);
    {
        pp_st_f32(_fp + 0 + 0 /*Vec3.x*/, pp_ld_f32(second + 4 /*Vec3.y*/) * pp_ld_f32(first + 8 /*Vec3.z*/) - pp_ld_f32(first + 4 /*Vec3.y*/) * pp_ld_f32(second + 8 /*Vec3.z*/));
        pp_st_f32(_fp + 0 + 4 /*Vec3.y*/, pp_ld_f32(second + 8 /*Vec3.z*/) * pp_ld_f32(first + 0 /*Vec3.x*/) - pp_ld_f32(first + 8 /*Vec3.z*/) * pp_ld_f32(second + 0 /*Vec3.x*/));
        pp_st_f32(_fp + 0 + 8 /*Vec3.z*/, pp_ld_f32(second + 0 /*Vec3.x*/) * pp_ld_f32(first + 4 /*Vec3.y*/) - pp_ld_f32(first + 0 /*Vec3.x*/) * pp_ld_f32(second + 4 /*Vec3.y*/));
        pp_st_f32(_fp + 0 + 0 /*Vec3.x*/, pp_ld_f32(origin + 0 /*Vec3.x*/) + pp_ld_f32(_fp + 0 + 0 /*Vec3.x*/));
        pp_st_f32(_fp + 0 + 4 /*Vec3.y*/, pp_ld_f32(origin + 4 /*Vec3.y*/) + pp_ld_f32(_fp + 0 + 4 /*Vec3.y*/));
        pp_st_f32(_fp + 0 + 8 /*Vec3.z*/, pp_ld_f32(origin + 8 /*Vec3.z*/) + pp_ld_f32(_fp + 0 + 8 /*Vec3.z*/));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(source + 12 /*Basis.second*/), pp_ai(output + 12 /*Basis.second*/), pp_ai(transform));
        pp_st_f32(output + 0 /*Basis.first*/ + 0 /*Vec3.x*/, pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle)));
        pp_st_f32(output + 0 /*Basis.first*/ + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(output + 0 /*Basis.first*/ + 8 /*Vec3.z*/, -pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle)));
        pp_st_f32(output + 24 /*Basis.third*/ + 0 /*Vec3.x*/, pp_ld_f32(output + 0 /*Basis.first*/ + 4 /*Vec3.y*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 8 /*Vec3.z*/) - pp_ld_f32(output + 12 /*Basis.second*/ + 4 /*Vec3.y*/) * pp_ld_f32(output + 0 /*Basis.first*/ + 8 /*Vec3.z*/));
        pp_st_f32(output + 24 /*Basis.third*/ + 4 /*Vec3.y*/, pp_ld_f32(output + 0 /*Basis.first*/ + 8 /*Vec3.z*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 0 /*Vec3.x*/) - pp_ld_f32(output + 12 /*Basis.second*/ + 8 /*Vec3.z*/) * pp_ld_f32(output + 0 /*Basis.first*/ + 0 /*Vec3.x*/));
        pp_st_f32(output + 24 /*Basis.third*/ + 8 /*Vec3.z*/, pp_ld_f32(output + 0 /*Basis.first*/ + 0 /*Vec3.x*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 4 /*Vec3.y*/) - pp_ld_f32(output + 12 /*Basis.second*/ + 0 /*Vec3.x*/) * pp_ld_f32(output + 0 /*Basis.first*/ + 4 /*Vec3.y*/));
        pp_st_f32(output + 0 /*Basis.first*/ + 0 /*Vec3.x*/, pp_ld_f32(output + 12 /*Basis.second*/ + 4 /*Vec3.y*/) * pp_ld_f32(output + 24 /*Basis.third*/ + 8 /*Vec3.z*/) - pp_ld_f32(output + 24 /*Basis.third*/ + 4 /*Vec3.y*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 8 /*Vec3.z*/));
        pp_st_f32(output + 0 /*Basis.first*/ + 4 /*Vec3.y*/, pp_ld_f32(output + 12 /*Basis.second*/ + 8 /*Vec3.z*/) * pp_ld_f32(output + 24 /*Basis.third*/ + 0 /*Vec3.x*/) - pp_ld_f32(output + 24 /*Basis.third*/ + 8 /*Vec3.z*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 0 /*Vec3.x*/));
        pp_st_f32(output + 0 /*Basis.first*/ + 8 /*Vec3.z*/, pp_ld_f32(output + 12 /*Basis.second*/ + 0 /*Vec3.x*/) * pp_ld_f32(output + 24 /*Basis.third*/ + 4 /*Vec3.y*/) - pp_ld_f32(output + 24 /*Basis.third*/ + 0 /*Vec3.x*/) * pp_ld_f32(output + 12 /*Basis.second*/ + 4 /*Vec3.y*/));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 0), pp_ai(position), pp_ai(output));
    }
}

PPRet pp_thunk_contact_impulse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_contact_impulse(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, a[4].v.i, a[5].v.i, a[6].v.i, a[7].v.i);
    return r;
}
const PPPortInfo pp_info_contact_impulse = { "contact_impulse", 0x800BCEE4u, "iiifiiii", 'v', 32, pp_thunk_contact_impulse, 'g' };
