/*
 * RaceStateMachine_Update — front-end and attract-mode state machine.
 *
 * Nine states on the game state word at 0x801170FC. State 0 waits for a
 * player to press a button and starts the main menu. State 1 drives the menu
 * (eight rows; pad mask 0x400 and 0x800 move up and down, 5 selects, 2 goes
 * back). States 2-5 run their screen updates and 6-8 handle back and select.
 * The tail latches the controller-present flag (0x80117350) and the abort
 * request (0x80157244).
 * menu_input_sound_updown, menu_input_sound_leftright and menu_input_sound_play take the pad
 * word in $a0, which this function leaves there; keep the load order.
 *
 * Native: the state word is walk_disable (the model names it by its other reader), the pad words players[], the controller records pads[], the level
 * objects the active list of level_obj_pool; the original's three exits (start the race, leave through the teardown, leave through the control
 * byte) are the exit kinds below. Every screen update, sound and menu call is a direct call.
 *
 * ROM: 0x800DB81C (2148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_level_obj.h"
#include "rom_calls.h"
void pp_menu_input_sound_play(s32 arg0);
void pp_pak_note_scan(u32 a0, u32 a1);

/* the converted callees, called directly */
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_music_start_selected(s32 mode);
void pp_pause_panel_setup(s32 kind);
void pp_player_mode_set(s32 player, s32 value);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_visual_objects_update(s32 action);

void race_teardown(void);
void fe_mainui_frame(void);   /* frontend/fe10_mainui.c: the players screen and race-state board update */
void msg_box_draw(void);      /* frontend/fe10_ptend.c: the pause message box */

#define MENU_STATE walk_disable        /* 0x801170FC */
#define CONTROLLER_PRESENT pause_pad_present      /* 0x80117350 */
#define MENU_FLIP pause_menu_flip               /* 0x80117354 */
#define SELECTED_PLAYER menu_player                /* 0x8015698C: p1_cur[5].buttons, the player that opened the menu */

enum { EXIT_NONE, EXIT_TEARDOWN, EXIT_CONTROL_BYTE };

void pp_RaceStateMachine_Update(void);

/* the converted callees, called directly */
SndCmdSlot *pp_snd_cmd_alloc(void);
void pp_snd_listeners_free(void);
void pp_snd_listeners_init(void);
void pp_players_frame_update(void);
void pp_race_go_start(void);
void pp_audio_options_input(void);
void pp_video_options_screen(void);
void pp_options_menu_input(void);

/* posts a command block of the given kind to the sound thread's queue */
static void post_sound_command(u8 kind)
{
    SndCmdSlot *msg;

    nat_lock_take(NAT_LOCK_SOUND);
    msg = pp_snd_cmd_alloc();
    msg->kind = kind;
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(msg);
}

static void reset_sequence(void)
{
    pp_pause_panel_setup(0);
    gScTimeEnabled = 0;
    post_sound_command(7);
}

/* the pad edge word of the player that opened the menu */
static u32 menu_flags(void)
{
    return NAT_AT(players, SELECTED_PLAYER).edge;
}

void pp_RaceStateMachine_Update(void)
{
    s32 exit_kind = EXIT_NONE;
    u32 state;

    if (MENU_STATE != 0)
        pp_pak_note_scan(0, 0);
    switch (MENU_STATE) {
    case 0: {
        s32 n = nplayers;
        s32 i;
        LevelObject *obj;

        if (n <= 0)
            return;
        for (i = 0; i < n; i++) {
            int hit = (NAT_AT(players, i).edge & 1) != 0;

            if (!hit)
                hit = NAT_AT(pads, i).connected == 0;
            if (hit)
                break;
        }
        if (i >= n)
            return;
        SELECTED_PLAYER = i;
        CONTROLLER_PRESENT = (u8)(NAT_AT(pads, i).connected == 0);
        pp_pause_panel_setup(1);
        menurow = 0;
        gScTimeEnabled = 1;
        post_sound_command(7);
        pp_snd_master_volume_queue(0.0f, pause_music_volume_amount, 1, 0);
        pp_snd_listeners_free();
        pp_players_frame_update();
        for (obj = level_object_of(level_obj_pool.active); obj != NULL; obj = level_object_of(obj->next)) {
            obj->state = 2;
            obj->handle = -1;
        }
        pp_player_mode_set(-1, 1);
        pp_visual_objects_update(1);
        pp_snd_play(0x2E, 0, 1, 0);
        break;
    }
    case 1: {
        u32 f = menu_flags();
        int start_race = 0;

        if (f & 2) {
            pp_snd_play(0x25, 0, 1, 0);
            switch (menurow) {
            case 0:
                start_race = 1;
                break;
            case 1: pp_pause_panel_setup(5); break;
            case 2:
                NAT_AT(player_board_active, SELECTED_PLAYER) = 1;
                pp_pause_panel_setup(4);
                break;
            case 3: pp_pause_panel_setup(2); break;
            case 4: pp_pause_panel_setup(3); break;
            case 5: pp_pause_panel_setup(6); break;
            case 6:
                if (race_clock < 15.0f) {
                    no_hud = 1;
                    exit_kind = EXIT_TEARDOWN;
                } else
                    pp_pause_panel_setup(7);
                break;
            case 7:
                if (race_clock < 15.0f) {
                    u32 o = gstate;

                    no_hud = 0;
                    exit_kind = ((o << 9) & 0x80000000u) ? EXIT_CONTROL_BYTE : EXIT_TEARDOWN;
                } else
                    pp_pause_panel_setup(8);
                break;
            default: break;
            }
        } else if (f & 0x400) {
            s32 r;

            pp_menu_input_sound_updown(f);
            r = (s32)menurow - 1;
            menurow = (u32)r;
            if (r < 0)
                menurow = 7;
        } else if (f & 0x800) {
            s32 r;

            pp_menu_input_sound_updown(f);
            r = (s32)menurow + 1;
            menurow = (u32)r;
            if (!(r < 8))
                menurow = 0;
        } else if (f & 5) {
            pp_menu_input_sound_play(f);
            start_race = 1;
        }
        if (start_race) {
            pp_pause_panel_setup(0);
            gScTimeEnabled = 0;
            pp_snd_listeners_init();
            post_sound_command(9);
            pp_music_start_selected(1);
            if (!((gstate << 10) & 0x80000000u))
                pp_music_start_selected(0);
            pp_race_go_start();
            pp_player_mode_set(-1, 0);
            return;
        }
        break;
    }
    case 2: pp_audio_options_input(); break;
    case 3: pp_video_options_screen(); break;
    case 4: fe_mainui_frame(); break;
    case 5: pp_options_menu_input(); break;
    case 6: {
        u32 f = menu_flags();

        if (f & 7) {
            pp_menu_input_sound_play(f);
            pp_pause_panel_setup(1);
        }
        break;
    }
    case 7:
    case 8: {
        u32 f = menu_flags();

        if (f & 0x3000) {
            MENU_FLIP = (u8)(MENU_FLIP == 0);
            pp_menu_input_sound_leftright(f);
            f = menu_flags();
        }
        if (f & 2) {
            if (MENU_FLIP != 0) {
                u32 o = gstate;
                u32 st = (u32)MENU_STATE;

                if (((o << 9) & 0x80000000u) && st == 8) {
                    exit_kind = EXIT_CONTROL_BYTE;
                } else {
                    no_hud = (s8)(st == 7);
                    exit_kind = EXIT_TEARDOWN;
                }
            } else
                pp_pause_panel_setup(1);
        } else if (f & 5) {
            pp_menu_input_sound_play(f);
            pp_pause_panel_setup(1);
        }
        break;
    }
    default: break;
    }
    if (exit_kind == EXIT_CONTROL_BYTE) {
        gRaceControlByte = 1;
        reset_sequence();
    } else if (exit_kind == EXIT_TEARDOWN) {
        reset_sequence();
        race_teardown();
    }
    state = (u32)MENU_STATE;
    if (state != 0) {
        const PadState *pad = &NAT_AT(pads, SELECTED_PLAYER);

        if ((u32)(pad->connected == 0) != (u32)(s32)CONTROLLER_PRESENT) {
            CONTROLLER_PRESENT = (u8)(pad->connected == 0);
            if (state != 5 && state != 4 && state != 2 && state != 3)
                msg_box_draw();
        }
    }
    if (abort_flag != 0) {
        no_hud = 0;
        reset_sequence();
        race_teardown();
    }
}

PPRet pp_thunk_RaceStateMachine_Update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_RaceStateMachine_Update();
    return r;
}
const PPPortInfo pp_info_RaceStateMachine_Update = { "RaceStateMachine_Update", 0x800DB81Cu, "", 'v', 32, pp_thunk_RaceStateMachine_Update, 'o' };
