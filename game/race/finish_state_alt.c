/*
 * finish_state_alt — one frame of the post-race results screen.
 *
 * Called by the race state handler while game state bit 0x00800000 is set. On the first
 * frame (byte 0x80114728 == 0) it shows the results menu boxes, selects the first
 * enabled results menu row (0..6, kept at 0x801391E0), creates the menu's blit and
 * sets the byte to 1. Every frame it runs blink_resurrecting_cars. Then, when
 * abort_flag is set, it leaves the screen: it releases the track data, the effect
 * nodes and the polygon pool, removes the blit, clears the screen, sends the sound
 * and audio queue messages, sets gstate_latch to 1 and requests game state 4 in
 * gstate_next. Otherwise, in results mode 1 (word 0x80138870) it runs
 * results_menu_input, and in mode 2 it reselects the resource type and redraws
 * the boxes when a pad edge bit (any_edge & 7) is set.
 *
 * ROM: 0x800F8B70 (556 bytes)
 * Native: the results menu, the blit handles and the queue are the native globals; the effect nodes are the typed freelist.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef RemoveBlit
void RemoveBlit(Blit *blit);
#undef split_views_setup_2p_narrow   /* the converted function, called directly */
s32 split_views_setup_2p_narrow(s32 players);
#undef track_data_release
#undef effect_node_free
#undef split_views_setup_2p_narrow
#undef RemoveBlit
void pp_results_menu_boxes_set(s32 mode);
void blink_resurrecting_cars(void);
SndCmdSlot * pp_snd_cmd_alloc(void);
void track_data_release(s32 arg0);
void effect_node_free(EffectNode *node, s32 unlink);
void pp_poly_pool_reset(void);
s32 split_views_setup_2p_narrow(s32 players);
void RemoveBlit(Blit *blit);
void gfx_fill_screen(u16 color);
void pp_results_menu_close(void);
void pp_results_menu_input(void);
void pp_menu_input_sound_play(s32 arg0);
s32 pp_results_menu_row_enabled(s32 row);

void pp_finish_state_alt(void);

void pp_finish_state_alt(void)
{
    if (results_menu_80114728.shown == 0) {
        pp_results_menu_boxes_set(1);
        results_menu.selected = 0;
        if (pp_results_menu_row_enabled(0) == 0) {
            for (;;) {
                s32 i = results_menu.selected + 1;

                results_menu.selected = i;
                if (i >= 7) {
                    results_menu.selected = 0;
                    break;
                }
                if (pp_results_menu_row_enabled(i) != 0)
                    break;
            }
        }
        results_menu_80114728.handle = (u32)NewMultiBlit(0, 0, 0x80114700u, 1);
        results_menu_80114728.shown = 1;
    }
    blink_resurrecting_cars();
    if (abort_flag != 0) {
        SndCmdSlot *msg;

        rom_osRecvMesg(0x80142728u, 0, 1);
        msg = pp_snd_cmd_alloc();
        msg->kind = 1;
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, nat_map_n64(msg), 0);
        track_data_release((s32)track_index);
        while (freelist != NULL)
            effect_node_free(freelist, 1);
        pp_poly_pool_reset();
        nplayers = 1;
        split_views_setup_2p_narrow(1);
        if (players_hud_blit != NULL) {
            RemoveBlit(players_hud_blit);
            players_hud_blit = NULL;
        }
        gfx_fill_screen(1);
        gstate_latch = 1;
        pp_results_menu_close();
        gstate_next = 4;
    } else if (results_menu.mode == 1) {
        pp_results_menu_input();
    } else if (results_menu.mode == 2) {
        if (any_edge & 7) {
            pp_menu_input_sound_play(4);
            pp_results_menu_boxes_set(1);
        }
    }
}

PPRet pp_thunk_finish_state_alt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_finish_state_alt();
    return r;
}
const PPPortInfo pp_info_finish_state_alt = { "finish_state_alt", 0x800F8B70u, "", 'v', 32, pp_thunk_finish_state_alt, 'g' };
