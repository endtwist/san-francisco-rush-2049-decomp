/*
 * video_options_screen — per-frame handler of the VIDEO options screen.
 *
 * Reads the buttons from the shared pad words (any_edge, any_repeat, any_cur) when
 * gstate & 0x7C03FFFE is non-zero, otherwise from the current player's
 * (unk_8015698C). Up and down (0x400, 0x800) move the selected row over the visible
 * rows, wrapping from 0 to 3. On rows 0 and 1 left and right
 * (0x1000, 0x2000, with auto-repeat) change the screen position offsets
 * y_offset and x_offset within -32 to 32, store them as the option bytes
 * screen_y_offset and screen_x_offset and call update_viewport. On row 3 button 2 resets
 * both offsets. Each frame it draws the screen with video_options_draw. When
 * gstate & 0x7C0000 is non-zero it also follows the current player's pad byte
 * (pads[player].connected) into controller_flag, calling video_options_title_box_set when
 * that changes. The screen is left on abort_flag (code 4) or leave_code (code 16).
 *
 * ROM: 0x800B8C14 (1252 bytes)
 * Native: the screen's state is the members of video_options (the flags at +0x1B8, +0x1BB and +0x1C0 keep the model's placeholder names:
 * adjust_on_1B8 is the deadline-pending flag, adjust_on_1BB[1] the confirm-pending flag, swap_rows the confirm choice), the button words are the
 * pad globals indexed by the current player (a player outside the table is a fault, NAT_AT), the options are `options`; the callees are direct calls
 * except the retrace deadline check (viDeadlinePassed), a libultra service that has no C definition yet.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef video_options_screen   /* rom_calls.h names the registry call; this file defines the function */
#undef video_options_draw     /* the function itself is called */

#define BTN_SHARED_PADS 0x7C03FFFEu   /* gstate bits: the screen reads the shared pad words */
#define BTN_PAD_FOLLOW 0x7C0000u      /* gstate bits: the title box follows the current player's controller */
#define BTN_LEFT_RIGHT 0x3000
#define BTN_LEFT 0x1000
#define BTN_UP_DOWN 0xC00
#define BTN_UP 0x400
#define OFFSET_LIMIT 32
#define ROWS 4

void pp_video_options_screen(void);
void pp_video_options_exit(void);
void pp_pause_panel_setup(s32 kind);
void pp_video_options_screen_setup(void);
void pp_menu_input_sound_play(s32 arg0);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_update_viewport(s32 x, s32 y);
void video_options_draw(void);
void pp_video_options_title_box_set(void);

/* menu_exit: closes the screen, then stores `code` in gstate_next when gstate & 0x7C03FFFE is non-zero, or else opens the pause panel. No ROM
 * function of its own. */
static void pp_menu_exit(s32 code)
{
    pp_video_options_exit();
    if (gstate & BTN_SHARED_PADS)
        gstate_next = code;
    else
        pp_pause_panel_setup(1);
}

/* one axis of the screen position: step, clamp to the limit */
static s32 offset_step(s32 offset, s32 delta)
{
    offset = offset + delta;
    if (offset < -OFFSET_LIMIT)
        offset = -OFFSET_LIMIT;
    else if (offset > OFFSET_LIMIT)
        offset = OFFSET_LIMIT;
    return offset;
}

void pp_video_options_screen(void)
{
    s32 btn;
    s32 rep;
    s32 hold;

    if (gstate & BTN_SHARED_PADS) {
        btn = (s32)any_edge;
        rep = (s32)any_repeat;
        hold = (s32)any_cur;
    } else {
        btn = (s32)NAT_AT(unk_80156998, unk_8015698C);
        rep = (s32)NAT_AT(repeat, unk_8015698C).buttons;
        hold = (s32)NAT_AT(p1_cur_words, unk_8015698C);
    }
    if (video_options.open == 0)
        pp_video_options_screen_setup();
    if (video_options.adjust_on_1B8 == 1) {
        if (viDeadlinePassed()) {
            video_options.adjust_on_1B8 = 0;
            video_options.adjust_on_1BB[1] = 1;
            video_options.swap_rows = 0;
        }
    } else if (video_options.adjust_on_1BB[1] == 1) {
        if (btn & 7) {
            pp_menu_input_sound_play(btn);
            if (btn & 4)
                video_options.swap_rows = 0;
            video_options.adjust_on_1BB[1] = 0;
        } else if (btn & BTN_LEFT_RIGHT) {
            pp_menu_input_sound_leftright(btn);
            video_options.swap_rows = (s8)!video_options.swap_rows;
        }
    } else if (btn & 5) {
        pp_menu_input_sound_play(btn);
        video_options.leave_code = 2;
    } else if (hold & BTN_LEFT_RIGHT) {
        if (rep & BTN_LEFT_RIGHT) {
            s32 dz = (rep & BTN_LEFT) ? -1 : 1;

            pp_menu_input_sound_leftright(btn);
            switch (video_options.selected_row) {
            case 0:
                video_options.y_offset = offset_step(video_options.y_offset, dz);
                options.screen_y_offset = (s8)video_options.y_offset;
                pp_update_viewport(video_options.x_offset, video_options.y_offset);
                break;
            case 1:
                video_options.x_offset = offset_step(video_options.x_offset, dz);
                options.screen_x_offset = (s8)video_options.x_offset;
                pp_update_viewport(video_options.x_offset, video_options.y_offset);
                break;
            }
        }
    } else if (btn & BTN_UP_DOWN) {
        s32 ds = (btn & BTN_UP) ? -1 : 1;

        pp_menu_input_sound_updown(btn);
        do {
            video_options.selected_row = video_options.selected_row + ds;
            if (video_options.selected_row > ROWS - 1)
                video_options.selected_row = 0;
            else if (video_options.selected_row < 0)
                video_options.selected_row = ROWS - 1;
        } while (NAT_AT(video_options_slot_active, video_options.selected_row).active == 0);
    } else if (btn & 2) {
        if (video_options.selected_row == 3) {
            video_options.y_offset = 0;
            video_options.x_offset = 0;
            options.screen_x_offset = 0;
            options.screen_y_offset = 0;
            unk_8011AD48 = 0;
            unk_80161398 = 0;
            pp_update_viewport(0, 0);
        }
    }
    video_options_draw();
    if (gstate & BTN_PAD_FOLLOW) {
        PadState *pad = &NAT_AT(pads, unk_8015698C);

        if (!pad->connected != video_options.controller_flag) {
            video_options.controller_flag = (s8)!pad->connected;
            pp_video_options_title_box_set();
        }
    }
    if (abort_flag)
        pp_menu_exit(4);
    else if (video_options.leave_code)
        pp_menu_exit(16);
}

PPRet pp_thunk_video_options_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_screen();
    return r;
}
const PPPortInfo pp_info_video_options_screen = { "video_options_screen", 0x800B8C14u, "", 'v', 32, pp_thunk_video_options_screen, 'g' };
