/*
 * init_view3 — starts the chase camera of a view.
 *
 * Sets the car's view and saved view bytes (+0x35D, +0x35E) to 2 and the rear
 * offsets 0x801526E0 and 0x801526F8 to 5 and 20 in demo mode (HUD flag 8),
 * otherwise to the track defaults.
 *
 * ROM: 0x800E9234 (148 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_init_view3(u32 arg0);

/* init_view3 @ 0x800E9234 */
void pp_init_view3(u32 arg0)
{
    {
        s8 temp_v0;
        pp_st_s8(arg0 + 862 * 1u, 2);
        temp_v0 = pp_ld_s8(arg0 + 860 * 1u);
        pp_st_s8(arg0 + 861 * 1u, pp_ld_s8(arg0 + 862 * 1u));
        if (pp_ld_s32(0x801174B4u) & 8)
            {
                pp_st_f32(0x801526E0u + (u32)temp_v0 * 4u, 5.0f);
                ST(chase_cam, temp_v0, offset_axis_scale, 2.0e1f);
            }
        else
            {
                pp_st_f32(0x801526E0u + (u32)temp_v0 * 4u, 3.0f);
                ST(chase_cam, temp_v0, offset_axis_scale, 16.0f);
            }
        pp_st_s8(0x80152574u + (u32)temp_v0 * 1u, 1);
    }
}

PPRet pp_thunk_init_view3(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_init_view3(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_init_view3 = { "init_view3", 0x800E9234u, "i", 'v', 32, pp_thunk_init_view3, 'g' };
