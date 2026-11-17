/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : random_int
 *   ROM addr : 0x800FD8DC   size: 284 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/random_int.c (byte-matched; lock src/blob/random_int.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/car_push_apply.c (see docs/058). */
#include "pp_rt.h"

void pp_car_push_apply(u32 car, u32 dir);

/* random_int @ 0x800FD8DC: mechanically ported by port.py */
void pp_car_push_apply(u32 car, u32 dir)
{
    PP_FRAME(_fp, 24);
    {
        f32 mag;
        f32 len;
        s32 i;
        if (pp_ld_s8(car + 1600 /*.unk640*/) == 0)
            {
                mag = pp_ld_f32(0x801247FCu);
            }
        else
            {
                mag = pp_ld_f32(0x80124800u);
            }
        len = (pp_ld_f32(dir + 0 * 4u) * pp_ld_f32(dir + 0 * 4u) + pp_ld_f32(dir + 1 * 4u) * pp_ld_f32(dir + 1 * 4u)) + pp_ld_f32(dir + 2 * 4u) * pp_ld_f32(dir + 2 * 4u);
        if (len < pp_ld_f32(0x80124804u))
            {
                pp_st_f32(_fp + 0 + 0 * 4u, mag);
                pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
            }
        else
            {
                len = mag / sqrtf(len);
                for (i = 0; i < 3; i++)
                    {
                        pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(dir + (u32)i * 4u) * len);
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 1952 /*.unk7A0*/ + 0 * 12u));
        pp_st_f32(car + 292 /*.unk124*/ + 0 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 1 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 1 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 2 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 2 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u));
    }
}

PPRet pp_thunk_car_push_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_push_apply(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_push_apply = { "car_push_apply", 0x800FD8DCu, "ii", 'v', 32, pp_thunk_car_push_apply, 'g' };
