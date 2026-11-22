/*
 * results_menu_input — handles the pad on the results menu.
 *
 * On A or B (pressed bits 0 and 1, word 0x8015694C) it consumes the press and acts on the selected row (0x801391E0); the row actions post sound commands and some tear down the race (track_data_release, effect_node_free,
 * poly_pool_reset, split_views_setup_2p_narrow, RemoveBlit). Up (0x400) and down (0x800) move the selection over enabled rows with the cursor sounds (sound 0x28 and 0x27, the button word passed to
 * menu_input_sound_updown), then results_menu_boxes_set refreshes the boxes.
 *
 * ROM: 0x800F87A0 (968 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef RemoveBlit
#undef track_data_release
#undef effect_node_free
#undef split_views_setup_2p_narrow
#undef race_teardown
void RemoveBlit(Blit *blit);
void track_data_release(s32 arg0);
void effect_node_free(EffectNode *node, s32 unlink);
s32 split_views_setup_2p_narrow(s32 players);
void race_teardown(void);
SndCmdSlot *pp_snd_cmd_alloc(void);
void pp_results_menu_close(void);
void pp_poly_pool_reset(void);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_results_menu_boxes_set(s32 mode);
s32 pp_results_menu_row_enabled(s32 row);

void pp_results_menu_input(void);

/* posts a command block of the given kind to the sound thread's queue */
static void post_sound_command(u8 kind)
{
    SndCmdSlot *msg;

    rom_osRecvMesg(0x80142728u, 0, 1);
    msg = pp_snd_cmd_alloc();
    msg->kind = kind;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(msg), 0);
}

/* leaves the results for a new race: drops the track data and the effect nodes, resets the polygon pool and the split screen */
static void release_race_for_restart(void)
{
    track_data_release((s32)track_index);
    while (freelist != 0) {
        effect_node_free(freelist, 1);
    }
    pp_poly_pool_reset();
    nplayers = 1;
    split_views_setup_2p_narrow(1);
    if (players_hud_blit != NULL) {
        RemoveBlit(players_hud_blit);
        players_hud_blit = NULL;
    }
}

void pp_results_menu_input(void)
{
    s32 buttons;

    buttons = any_edge;
    if (buttons & 3) {
        pp_menu_input_sound_play(buttons);
        switch (results_menu.selected) {
        case 0:
            pp_results_menu_boxes_set(2);
            break;
        case 1:
            if (game_mode == 2) {
                post_sound_command(1);
                release_race_for_restart();
                pp_results_menu_close();
                gstate_latch = 262144;
                gstate_next = 4;
            } else {
                pp_results_menu_close();
                no_hud = 1;
                post_sound_command(7);
                race_teardown();
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            post_sound_command(1);
            release_race_for_restart();
            if (results_menu.selected == 2) {
                gstate_latch = 64;
            } else if (results_menu.selected == 3) {
                gstate_latch = 128;
            } else if (results_menu.selected == 4) {
                gstate_latch = 256;
            } else if (results_menu.selected == 5) {
                gstate_latch = 16384;
            } else if (results_menu.selected == 6) {
                gstate_latch = 16;
            }
            pp_results_menu_close();
            gstate_next = 4;
            break;
        }
    } else {
        buttons = any_repeat;
        if (buttons & 1024) {
            pp_menu_input_sound_updown(buttons);
            do {
                results_menu.selected = results_menu.selected - 1;
                if (results_menu.selected < 0) {
                    results_menu.selected = 6;
                }
            } while (pp_results_menu_row_enabled(results_menu.selected) == 0);
        } else if (buttons & 2048) {
            pp_menu_input_sound_updown(buttons);
            do {
                results_menu.selected = results_menu.selected + 1;
                if (results_menu.selected >= 7) {
                    results_menu.selected = 0;
                }
            } while (pp_results_menu_row_enabled(results_menu.selected) == 0);
        }
    }
}

PPRet pp_thunk_results_menu_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_menu_input();
    return r;
}
const PPPortInfo pp_info_results_menu_input = { "results_menu_input", 0x800F87A0u, "", 'v', 32, pp_thunk_results_menu_input, 'o' };
