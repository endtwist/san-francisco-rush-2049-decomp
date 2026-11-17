/*
 * ui_prim_depth_set — emits the primitive depth command when the depth changes.
 *
 * If arg0 differs from the stored depth (s16 0x8012E67A) it appends a primitive-depth RDP command with arg0 to the display list and stores the value.
 *
 * ROM: 0x8008A644 (96 bytes)
 */
#include "pp_rt.h"

void pp_ui_prim_depth_set(u16 arg0);

void pp_ui_prim_depth_set(u16 arg0)
{
    {
        s32 temp_v1;
        if ((u16)pp_ld_s16(0x8012E67Au) != arg0)
            {
                temp_v1 = pp_ld_s32(0x80149438u);
                pp_st_s32(0x80149438u, temp_v1 + 8);
                if (arg0 << 16)
                    {
                    }
                pp_st_s32((u32)(temp_v1 + 0), (s32)3992977408u);
                pp_st_s32((u32)(temp_v1 + 4), (s32)(((arg0 & (u32)65535) << 16) | 0));
                pp_st_s16(0x8012E67Au, (s16)arg0);
            }
        pp_call_v(0x800878E0u, "i", "ui_draw_flags_set", 1, pp_ai(16));
    }
}

PPRet pp_thunk_ui_prim_depth_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_prim_depth_set((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ui_prim_depth_set = { "ui_prim_depth_set", 0x8008A644u, "i", 'v', 32, pp_thunk_ui_prim_depth_set, 'g' };
