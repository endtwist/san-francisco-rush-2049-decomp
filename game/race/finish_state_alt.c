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
#include "native/nat_locks.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef RemoveBlit
void RemoveBlit(Blit *blit);
#undef split_views_setup_2p_narrow   /* the converted function, called directly */
s32 split_views_setup_2p_narrow(s32 players);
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

Blit *pp_NewMultiBlit(s16 ulx, s16 uly, const BlitDescriptor *mblit, s16 nblits);   /* hud/NewMultiBlit.c */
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
        {
            /* the results menu's blit descriptor: the model holds its 36 bytes as members of unk_801146EC (texture word, eight halfwords,
             * four words) */
            BlitDescriptor menu_blit;

            menu_blit.texname = unk_801146EC.unk_14;
            menu_blit.dulx = unk_801146EC.unk_18[0];
            menu_blit.duly = unk_801146EC.unk_18[1];
            menu_blit.width = unk_801146EC.unk_18[2];
            menu_blit.height = unk_801146EC.unk_18[3];
            menu_blit.top = unk_801146EC.unk_18[4];
            menu_blit.bot = unk_801146EC.unk_18[5];
            menu_blit.left = unk_801146EC.unk_18[6];
            menu_blit.right = unk_801146EC.unk_18[7];
            menu_blit.zdepth = unk_801146EC.unk_28[0];
            menu_blit.alpha = unk_801146EC.unk_28[1];
            menu_blit.animfunc = unk_801146EC.unk_28[2];
            menu_blit.animid = unk_801146EC.unk_28[3];
            results_menu_80114728.handle = nat_map_n64(pp_NewMultiBlit(0, 0, &menu_blit, 1));
        }
        results_menu_80114728.shown = 1;
    }
    blink_resurrecting_cars();
    if (abort_flag != 0) {
        SndCmdSlot *msg;

        nat_lock_take(NAT_LOCK_SOUND);
        msg = pp_snd_cmd_alloc();
        msg->kind = 1;
        nat_lock_give(NAT_LOCK_SOUND);
        nat_snd_cmd_send(msg);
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
