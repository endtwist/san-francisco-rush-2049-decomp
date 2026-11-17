/*
 * syminit — initialises the physics state of a car.
 *
 * Calls initialize on the body, sets the input fields to neutral (wheel,
 * clutch and brake 0, throttle 1.0, gear 1), then runs road and positions and
 * sets the rpm (s16 at +0x7D0) from the engine angular velocity scaled by two
 * constants.
 *
 * ROM: 0x800D11BC (140 bytes)
 */
#include "pp_rt.h"

void pp_syminit(u32 arg0);

/* syminit @ 0x800D11BC */
void pp_syminit(u32 arg0)
{
    {
        pp_call_v(0x800D1004u, "i", "initialize", 1, pp_ai(arg0));
        {
            f32 z = 0.0f;
            pp_st_f32(arg0 + 1824 * 1u, z);
            pp_st_f32(arg0 + 1828 * 1u, z);
            pp_st_f32(arg0 + 1832 * 1u, z);
            pp_st_f32(arg0 + 1836 * 1u, 1.0f);
            pp_st_s8(arg0 + 1840 * 1u, 1);
        }
        pp_call_v(0x800CF06Cu, "i", "road", 1, pp_ai(arg0));
        pp_call_v(0x800D0424u, "i", "positions", 1, pp_ai(arg0));
        pp_st_s16(arg0 + 2000 * 1u, (s16)pp_f2i_s32((pp_ld_f32(arg0 + 1032 * 1u) * pp_ld_f32(0x8012416Cu)) * pp_ld_f32(0x80124170u)));
    }
}

PPRet pp_thunk_syminit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_syminit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_syminit = { "syminit", 0x800D11BCu, "i", 'v', 32, pp_thunk_syminit, 'g' };
