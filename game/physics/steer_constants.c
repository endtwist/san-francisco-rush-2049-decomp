/*
 * steer_constants — derives the steering constants of a car from its parameters.
 *
 * Reads the car's parameter block (car+0) and writes two floats: car+0x3C4
 * (the steering gain used by the controls: steer angle = gain * wheel input)
 * = 540 / params[+0x50] * a constant at 0x80124134, and car+0x3C8 = params[+0x54]
 * * params[+0x50] / (mass car+0x5BC * params[+0x90] / wheelbase car+0x5C8).
 *
 * ROM: 0x800D0894 (80 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_steer_constants(u32 arg0);

/* steer_constants @ 0x800D0894 */
void pp_steer_constants(u32 arg0)
{
    {
        u32 temp_v0;
        temp_v0 = pp_ld_u32(arg0 + 0 * 1u);
        pp_st_f32(arg0 + 964 * 1u, (5.4e2f / pp_ld_f32(temp_v0 + 80 * 1u)) * LD(k_steer.gain_scale));
        pp_st_f32(arg0 + 968 * 1u, (pp_ld_f32(temp_v0 + 84 * 1u) * pp_ld_f32(temp_v0 + 80 * 1u)) / (pp_ld_f32(arg0 + 1468 * 1u) * (pp_ld_f32(temp_v0 + 144 * 1u) / pp_ld_f32(arg0 + 1480 * 1u))));
    }
}

PPRet pp_thunk_steer_constants(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_steer_constants(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_steer_constants = { "steer_constants", 0x800D0894u, "i", 'v', 32, pp_thunk_steer_constants, 'g' };
