/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : car_car_contact
 *   ROM addr : 0x800CED3C   size: 816 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/menu_audio_settings.c (byte-matched; lock src/blob/menu_audio_settings.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/car_car_contact.c (see docs/058). */
#include "pp_rt.h"

void pp_car_car_contact(u32 vehicle);

/* car_car_contact @ 0x800CED3C: mechanically ported by port.py */
void pp_car_car_contact(u32 vehicle)
{
    PP_FRAME(_fp, 40);
    {
        u32 other;
        u32 point;
        u32 value;
        f32 length;
        s32 offset;
        if (pp_ld_s8(0x8017A4D8u) && pp_ld_s32(0x8014A110u) != 1)
            return;
        if (!pp_ld_s8(vehicle + 2026 /*Vehicle2056.enabled*/))
            return;
        if (pp_ld_s32(0x8014A110u) == 2)
            return;
        for (other = vehicle + 1 * 2056u; other < 0x8014D280u; ({ u32 _o = other; other += 2056u; _o; }))
            {
                if (!pp_ld_s16(other + 1992 /*Vehicle2056.active*/) || !pp_ld_s8(other + 2026 /*Vehicle2056.enabled*/))
                    continue;
                pp_st_f32(_fp + 0 + 0 /*Vec3.x*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/));
                pp_st_f32(_fp + 0 + 4 /*Vec3.y*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/));
                pp_st_f32(_fp + 0 + 8 /*Vec3.z*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/));
                length = 0.0f;
                for (value = _fp + 0; value < _fp + 0 + 1 * 12u; ({ u32 _o = value; value += 4u; _o; }))
                    length = length + pp_ld_f32(value) * pp_ld_f32(value);
                if (length > (pp_ld_f32(vehicle + 1620 /*Vehicle2056.radius*/) + pp_ld_f32(other + 1620 /*Vehicle2056.radius*/)) * (pp_ld_f32(vehicle + 1620 /*Vehicle2056.radius*/) + pp_ld_f32(other + 1620 /*Vehicle2056.radius*/)))
                    continue;
                for (offset = 0, point = vehicle + 244 /*Vehicle2056.corners*/; offset < (s32)48u; offset = offset + (s32)12u, ({ u32 _o = point; point += 12u; _o; }))
                    {
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(point), pp_ai(_fp + 12), pp_ai(vehicle + 1952 /*Vehicle2056.basis*/));
                        pp_st_f32(_fp + 12 + 0 /*Vec3.x*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/) + pp_ld_f32(_fp + 12 + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 12 + 4 /*Vec3.y*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/) + pp_ld_f32(_fp + 12 + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 12 + 8 /*Vec3.z*/, pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/) + pp_ld_f32(_fp + 12 + 8 /*Vec3.z*/));
                        pp_st_f32(_fp + 12 + 0 /*Vec3.x*/, pp_ld_f32(_fp + 12 + 0 /*Vec3.x*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 12 + 4 /*Vec3.y*/, pp_ld_f32(_fp + 12 + 4 /*Vec3.y*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 12 + 8 /*Vec3.z*/, pp_ld_f32(_fp + 12 + 8 /*Vec3.z*/) - pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 24), pp_ai(other + 1952 /*Vehicle2056.basis*/));
                        if ((s32)pp_call_i(0x800CEC8Cu, "iif", "func_800CEC8C", 3, pp_ai(other), pp_ai(_fp + 24), pp_af(5.0f)))
                            {
                                pp_call_v(0x800CE358u, "iiiiif", "menu_options_screen", 6, pp_ai(vehicle), pp_ai(vehicle), pp_ai(other), pp_ai(_fp + 0), pp_ai(_fp + 24), pp_af(5.0f));
                                return;
                            }
                    }
                for (offset = 0, point = other + 244 /*Vehicle2056.corners*/; offset != (s32)48u; offset = offset + (s32)12u, ({ u32 _o = point; point += 12u; _o; }))
                    {
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(point), pp_ai(_fp + 12), pp_ai(other + 1952 /*Vehicle2056.basis*/));
                        pp_st_f32(_fp + 12 + 0 /*Vec3.x*/, pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/) + pp_ld_f32(_fp + 12 + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 12 + 4 /*Vec3.y*/, pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/) + pp_ld_f32(_fp + 12 + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 12 + 8 /*Vec3.z*/, pp_ld_f32(other + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/) + pp_ld_f32(_fp + 12 + 8 /*Vec3.z*/));
                        pp_st_f32(_fp + 12 + 0 /*Vec3.x*/, pp_ld_f32(_fp + 12 + 0 /*Vec3.x*/) - pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 0 /*Vec3.x*/));
                        pp_st_f32(_fp + 12 + 4 /*Vec3.y*/, pp_ld_f32(_fp + 12 + 4 /*Vec3.y*/) - pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 4 /*Vec3.y*/));
                        pp_st_f32(_fp + 12 + 8 /*Vec3.z*/, pp_ld_f32(_fp + 12 + 8 /*Vec3.z*/) - pp_ld_f32(vehicle + 1940 /*Vehicle2056.position*/ + 8 /*Vec3.z*/));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 24), pp_ai(vehicle + 1952 /*Vehicle2056.basis*/));
                        if ((s32)pp_call_i(0x800CEC8Cu, "iif", "func_800CEC8C", 3, pp_ai(vehicle), pp_ai(_fp + 24), pp_af(5.0f)))
                            {
                                pp_call_v(0x800CE358u, "iiiiif", "menu_options_screen", 6, pp_ai(vehicle), pp_ai(other), pp_ai(vehicle), pp_ai(_fp + 0), pp_ai(_fp + 24), pp_af(5.0f));
                                return;
                            }
                    }
            }
    }
}

PPRet pp_thunk_car_car_contact(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_car_contact(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_car_contact = { "car_car_contact", 0x800CED3Cu, "i", 'v', 32, pp_thunk_car_car_contact, 'g' };
