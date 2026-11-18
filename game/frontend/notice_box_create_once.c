/*
 * notice_box_create_once — creates the notice boxes once.
 *
 * Guarded by a flag (cleared by the video options exit), it measures the notice text with the current font and creates two boxes with ui_box_create, placed from the rectangles at 0x8011AD38 / 0x8011AD70, and
 * starts a loop sound. The pad records (0x80156CF0) decide which boxes are made.
 *
 * ROM: 0x8010E8B4 (340 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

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
                        rom_osRecvMesg(0x801461D0u, 0, 1);
                        sp44 = text_font_set(13);
                        rom_osSendMesg(0x801461D0u, 0, 0);
                        ST(video_options.controller_flag, (s8)(pp_ld_u8(0x80156CF0u + (u32)(pp_ld_s32(0x8015698Cu) * 16) * 1u) == 0));
                        video_options_title_box_set();
                        temp_t0 = (s16)(text_line_height() * 2 + 10);
                        ui_box_create(pp_ld_s32(0x8011AD70u + 0 * 1u) - 8, temp_t0 - 4, pp_ld_s32(0x8011AD70u + 0 * 1u) + pp_ld_s32(0x8011AD70u + 4 * 1u) + 8, temp_t0 + pp_ld_s32(0x8011AD70u + 8 * 1u) + 4, 176, 0, 0, 0);
                    }
                ui_box_create(20, 136, 300, 204, 176, 0, 0, 0);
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
