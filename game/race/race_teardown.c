/*
 * race_teardown — end-of-race teardown.
 *
 * Stops the sounds, runs the records screen, resets the car sounds, frees the
 * sound listeners and entities, and requests the next game state.
 *
 * Native: the state is the model's roots (num_cars, cars[].slot_7C6, players_hud_blit, freelist, no_hud, nplayers, gstate_next); the sound
 * command node is a SndCmdSlot (as results_menu_input posts it); every callee goes through the registry with its integer operands (the
 * overlay entry fe_after_title_screen at 0x8038F454 has no unit). No session calls the function: its evidence is targeted cases.
 *
 * ROM: 0x800D5A04 (428 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef split_views_setup_2p_narrow   /* the converted function, called directly */
s32 split_views_setup_2p_narrow(s32 players);
#undef race_hud_release
#undef RemoveBlit
#undef effect_node_free
#undef track_data_release
#undef split_views_setup_2p_narrow
#undef controller_and_player_input_clear
SndCmdSlot * pp_snd_cmd_alloc(void);
void pp_race_countdown_numbers_draw(s32 show);
void race_hud_release(void);
void RemoveBlit(Blit *blit);
void pp_players_frame_update(void);
void pp_snd_listeners_free(void);
void effect_node_free(EffectNode *node, s32 unlink);
void pp_poly_pool_reset(void);
void track_data_release(s32 arg0);
s32 split_views_setup_2p_narrow(s32 players);
void pp_playgame_state_change(void);
void controller_and_player_input_clear(void);
void pp_car_sound_reset(s16 arg0);
#undef race_teardown   /* rom_calls.h names the callers' macro; this file defines the function */
#undef RemoveBlit
void RemoveBlit(Blit *blit);

void race_teardown(void);

/* the sound command of the end of a race: kind 7 (as post_sound_command of results_menu_input) */
static void post_sound_command(u8 kind)
{
    SndCmdSlot *msg;

    rom_osRecvMesg(0x80142728u, 0, 1);
    msg = pp_snd_cmd_alloc();
    msg->kind = kind;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(msg), 0);
}

/* race_teardown @ 0x800D5A04 */
void race_teardown(void)
{
    s16 i;

    pp_race_countdown_numbers_draw(0);
    race_hud_release();
    if (players_hud_blit != NULL) {
        RemoveBlit(players_hud_blit);
        players_hud_blit = NULL;
    }
    for (i = 0; i < num_cars; i++)
        pp_car_sound_reset(cars[NAT_IDX(i, 9)].slot_7C6);
    pp_players_frame_update();
    pp_snd_listeners_free();
    while (freelist != NULL)
        effect_node_free(freelist, 1);
    pp_poly_pool_reset();
    post_sound_command(7);
    if (no_hud) {
        gstate_next = 262144;
    } else {
        ghost_race_setup();
        track_data_release((s32)track_index);
        nplayers = 1;
        split_views_setup_2p_narrow(1);
        gstate_next = 4;
        pp_playgame_state_change();
        pp_call_v(0x8038F454u, "", "fe_after_title_screen", 0);
    }
    controller_and_player_input_clear();
}

PPRet pp_thunk_race_teardown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    race_teardown();
    return r;
}
const PPPortInfo pp_info_race_teardown = { "race_teardown", 0x800D5A04u, "", 'v', 32, pp_thunk_race_teardown, 'g' };
