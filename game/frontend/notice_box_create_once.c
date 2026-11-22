/*
 * notice_box_create_once — creates the notice boxes once.
 *
 * Guarded by a flag (cleared by the video options exit), it measures the notice text with the current font and creates two boxes with ui_box_create, placed from the rectangles at 0x8011AD38 / 0x8011AD70, and
 * starts a loop sound. The pad records (0x80156CF0) decide which boxes are made.
 *
 * ROM: 0x8010E8B4 (340 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
void pp_video_options_title_box_set(void);
s32 pp_text_font_set(s32 selection);
arr_80116DE4_t * pp_ui_box_create(s32 x1, s32 y1, s32 x2, s32 y2, s32 style, s32 word40, s32 word44, s32 own);

s32 pp_notice_box_create_once(s32 arg0);

s32 pp_notice_box_create_once(s32 arg0)
{
    s16 line_y;

    (void)arg0;
    if (unk_8011AD38 == 0) {
        if (!(gstate & 2080636926)) {
            rom_osRecvMesg(0x801461D0u, 0, 1);
            pp_text_font_set(13);
            rom_osSendMesg(0x801461D0u, 0, 0);
            /* the controller flag is set when the pad of the player at 0x8015698C is not connected */
            video_options.controller_flag = (s8)(pads[nat_idx(unk_8015698C, 4)].connected == 0);
            pp_video_options_title_box_set();
            line_y = (s16)(pp_text_line_height() * 2 + 10);
            pp_ui_box_create(video_options.name_box_x - 8, line_y - 4, video_options.name_box_x + (s32)video_options.name_box_width + 8, line_y + (s32)video_options.name_box_height + 4, 176, 0, 0, 0);
        }
        pp_ui_box_create(20, 136, 300, 204, 176, 0, 0, 0);
        unk_8011AD38 = 1;
    }
    return 1;
}

PPRet pp_thunk_notice_box_create_once(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_notice_box_create_once((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_notice_box_create_once = { "notice_box_create_once", 0x8010E8B4u, "i", 'i', 32, pp_thunk_notice_box_create_once, 'g' };
