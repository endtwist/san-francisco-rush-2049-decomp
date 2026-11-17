/*
 * notice_box_create_once — creates the notice boxes once.
 *
 * Guarded by a flag (cleared by the video options exit), it measures the notice text with the current font and creates two boxes with ui_box_create, placed from the rectangles at 0x8011AD38 / 0x8011AD70, and
 * starts a loop sound. The pad records (0x80156CF0) decide which boxes are made.
 *
 * ROM: 0x8010E8B4 (340 bytes)
 */
#include "pp_rt.h"

s32 pp_notice_box_create_once(s32 arg0);

s32 pp_notice_box_create_once(s32 arg0)
{
    {
        s32 sp44;
        s16 temp_t0;
        if (pp_ld_s8(0x8011AD38u) == 0)
            {
                if (!(pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        (s32)pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                        sp44 = (s32)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(13));
                        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                        pp_st_s8(0x8011AD6Cu, (s8)(pp_ld_u8(0x80156CF0u + (u32)(pp_ld_s32(0x8015698Cu) * 16) * 1u) == 0));
                        pp_call_v(0x800B574Cu, "", "video_options_title_box_set", 0);
                        temp_t0 = (s16)((s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0) * 2 + 10);
                        (s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai((u32)(pp_ld_s32(0x8011AD70u + 0 * 1u) - 8)), pp_ai((u32)(temp_t0 - 4)), pp_ai((u32)(pp_ld_s32(0x8011AD70u + 0 * 1u) + pp_ld_s32(0x8011AD70u + 4 * 1u) + 8)), pp_ai((u32)(temp_t0 + pp_ld_s32(0x8011AD70u + 8 * 1u) + 4)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0));
                    }
                (s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ui_box_create", 8, pp_ai(20), pp_ai(136), pp_ai(300), pp_ai(204), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0));
                pp_st_s8(0x8011AD38u, 1);
            }
        return 1;
    }
}

PPRet pp_thunk_notice_box_create_once(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_notice_box_create_once((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_notice_box_create_once = { "notice_box_create_once", 0x8010E8B4u, "i", 'i', 32, pp_thunk_notice_box_create_once, 'g' };
