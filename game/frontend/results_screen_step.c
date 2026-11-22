/*
 * results_screen_step — per-frame step of the post-race screens.
 *
 * On the first frame (0x801148A4 == 0) it runs results_flow_update, pp_pak_note_scan(1, 0) and visual_objects_update. With the abort flag (0x80157244) set it goes to mode 0. Otherwise it switches on the screen state
 * (0x80140B20): it calls results_standings_text, unlocks_msg_update and GetHighScoreName, and changes mode with results_screen_mode_set; it also uses deadlines (viDeadlinePassed) and button presses.
 *
 * ROM: 0x800F64D4 (976 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef ui_box_release
void pp_ui_box_release(arr_80116DE4_t *box);
s32 pp_viDeadlinePassed(void);
PakEntrySlot *pp_pak_ghost_compress(GhostHeader *arg0, s8 *arg1);
void pp_results_standings_text(void);
void pp_ghost_save_update(void);
void pp_unlocks_msg_update(void);
void pp_results_flow_update(void);
void pp_res_release_by_id(s32 a);
void pp_visual_objects_update(s32 action);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_results_screen_mode_set(s32 mode);
void pp_GetHighScoreName(s32 player);
void pp_menu_input_sound_play(s32 arg0);
void pp_pak_note_scan(u32 a0, u32 a1);

void pp_results_screen_step(void);
s32 (pak_ghost_save)(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard);   /* the native function; the name in parentheses bypasses the registry macro of rom_calls.h */

void pp_results_screen_step(void)
{
    s32 i;
    s32 flag;

    if (results.started == 0) {
        pp_results_flow_update();
        pp_pak_note_scan(1, 0);
        pp_visual_objects_update(0);
    }
    if (abort_flag != 0) {
        pp_results_screen_mode_set(0);
        return;
    }
    switch (cur_80140B20) {
    case 1:
        pp_unlocks_msg_update();
        break;
    case 2:
        for (i = 0; i < num_humans; i++) {
            if ((players[nat_idx(i, 4)].edge & 3) != 0 || pp_viDeadlinePassed() != 0) {
                pp_menu_input_sound_play(players[nat_idx(i, 4)].edge);
                pp_results_screen_mode_set(3);
            }
        }
        break;
    case 3:
        flag = 1;
        for (i = 0; i < num_humans; i++) {
            if (new_aux[nat_idx(i, 4)].flag == 1) {
                pp_GetHighScoreName(i);
                flag = 0;
            } else if (results_boxes[nat_idx(i, 4)].handle != NULL) {
                pp_ui_box_release(results_boxes[i].handle);
                results_boxes[i].handle = NULL;
            }
        }
        if (flag == 1) {
            if (game_mode == 2 && ghost_save_header != NULL) {
                pp_res_release_by_id(track_index + 139);
                ghost.compressed = pp_pak_ghost_compress(ghost_save_header, (s8 *)&ghost_entry_pages);
                ghost_save_header = NULL;
                if (unlocks.all_unlocked != 0) {
                    pp_results_screen_mode_set(4);
                } else {
                    (pak_ghost_save)((s32)ghost.save_port, players[0].handle_48, ghost.compressed, 1);
                    ghost.compressed = NULL;
                    pp_results_screen_mode_set(5);
                }
            } else {
                pp_results_screen_mode_set(5);
            }
        }
        break;
    case 4:
        pp_pak_note_scan(0, 0);
        pp_ghost_save_update();
        break;
    case 5:
        if (game_mode != 2 && (any_edge & 12288) != 0) {
            pp_menu_input_sound_leftright(any_edge);
            if (results.record_kind == 0) {
                results.record_kind = 1;
            } else {
                results.record_kind = 0;
            }
            pp_results_standings_text();
            viScheduleTick(15.0f);
        } else if ((any_edge & 3) != 0 || pp_viDeadlinePassed() != 0) {
            if (game_mode != 2 && pp_viDeadlinePassed() != 0 && results.record_kind == 0) {
                results.record_kind = 1;
                pp_results_standings_text();
                viScheduleTick(15.0f);
            } else {
                pp_menu_input_sound_play(any_edge);
                pp_results_screen_mode_set(0);
            }
        }
        break;
    }
}

PPRet pp_thunk_results_screen_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_screen_step();
    return r;
}
const PPPortInfo pp_info_results_screen_step = { "results_screen_step", 0x800F64D4u, "", 'v', 32, pp_thunk_results_screen_step, 'g' };
