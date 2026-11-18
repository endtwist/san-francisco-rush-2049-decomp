/*
 * ui_clip_rect_set — sets the 2D clip rectangle.
 *
 * Stores left, top, right and bottom (0x8012E60C, 0x8012E668, 0x8012E610, 0x8012E674); a negative left or top becomes 0 and a negative right or bottom the screen
 * size minus one.
 *
 * ROM: 0x8008A3E4 (136 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

void pp_ui_clip_rect_set(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    {
        s32 temp_v0;
        s32 temp_v0_2;
        if (arg0 < 0)
            {
                pp_st_s32(0x8012E60Cu, 0);
            }
        else
            {
                pp_st_s32(0x8012E60Cu, arg0);
            }
        if (arg1 < 0)
            {
                pp_st_s32(0x8012E668u, 0);
            }
        else
            {
                pp_st_s32(0x8012E668u, arg1);
            }
        temp_v0 = LD(g_video.width) - 1;
        if (temp_v0 < arg2)
            {
                pp_st_s32(0x8012E610u, temp_v0);
            }
        else
            {
                pp_st_s32(0x8012E610u, arg2);
            }
        temp_v0_2 = LD(g_video.height) - 1;
        if (temp_v0_2 < arg3)
            {
                pp_st_s32(0x8012E674u, temp_v0_2);
                return;
            }
        pp_st_s32(0x8012E674u, arg3);
    }
}

PPRet pp_thunk_ui_clip_rect_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_clip_rect_set((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_ui_clip_rect_set = { "ui_clip_rect_set", 0x8008A3E4u, "iiii", 'v', 32, pp_thunk_ui_clip_rect_set, 'g' };
