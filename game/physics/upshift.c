/*
 * upshift — moves a car up one gear when the shift timer allows it.
 *
 * If the gear (s16 +0x3F4) is below 4 and the shift-lockout time (+0x658) is
 * earlier than the model clock (+0x714), the gear goes up by one and the
 * lockout is set to the clock plus 1.0.
 *
 * ROM: 0x800E30F4 (72 bytes)
 */
#include "pp_rt.h"

void pp_upshift(u32 arg0);

/* upshift @ 0x800E30F4 */
void pp_upshift(u32 arg0)
{
    {
        f32 temp_f0;
        s16 temp_v0;
        temp_v0 = pp_ld_s16(arg0 + 1012 * 1u);
        if (temp_v0 < 4)
            {
                temp_f0 = pp_ld_f32(arg0 + 1812 * 1u);
                if (pp_ld_f32(arg0 + 1624 * 1u) < temp_f0)
                    {
                        pp_st_s16(arg0 + 1012 * 1u, (s16)(temp_v0 + 1));
                        pp_st_f32(arg0 + 1624 * 1u, temp_f0 + 1.0f);
                    }
            }
    }
}

PPRet pp_thunk_upshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_upshift(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_upshift = { "upshift", 0x800E30F4u, "i", 'v', 32, pp_thunk_upshift, 'g' };
