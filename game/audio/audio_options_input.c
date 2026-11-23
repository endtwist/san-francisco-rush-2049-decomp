/*
 * audio_options_input — per-frame input handler of the audio options screen.
 *
 * Reads the pad's new-press word (the combined any_edge word when debug_flags &
 * 0x7C03FFFE is non-zero, otherwise the current player's). If audio_options.open
 * is 0 it first builds the screen with audio_options_setup. Button 0x1 or 0x4
 * plays the confirm sound (menu_input_sound_play) and sets audio_options.leave_state
 * to 2 (leave). Button 0x2 on row 2 posts a sound command and starts the chosen
 * song. 0x400 / 0x800 move the selected row (audio_options.selected_row, 0..3,
 * wrapping) and play the menu_input_sound_updown sound. 0x1000 / 0x2000 change
 * the selected row's setting: row 0 option byte 13 and row 1 option byte 12 (both
 * 0..10, wrapping), row 2 the song number (audio_options.song, 0..13, also stored
 * in audio_options.current_song and option byte 14, and the song is started), row 3
 * toggles option byte 15 and posts snd_cmd_music_fade_post. Volume changes go
 * through snd_master_volume_queue. The settings are the options record.
 *
 * Every frame it then runs audio_options_anim and, in the modes selected by
 * debug_flags & 0x7C0000, flips audio_options.controller_flag and calls audio_options_title_box_set when
 * the player's flag changes. When abort_flag is set or the leave value is
 * non-zero it calls audio_options_exit and either sets gstate_next to 4 / 16 (in
 * the any_edge modes) or calls pp_pause_panel_setup(1).
 *
 * ROM: 0x800D7634 (1804 bytes)
 * Native: the screen state is audio_options, the settings are options, the pad words any_edge / pad_edge_latched[] (indexed by the current player,
 * menu_player, checked against the table length) and pads[]. The original also read the two stick floats of pad_axes and the address of the
 * pad record into locals nothing used afterwards; they are not reproduced. The sound command block is the SndCmdSlot snd_cmd_alloc returns
 * (its address goes to the queue as the message); the callees are registry calls.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
void pp_audio_options_exit(void);
void pp_audio_options_title_box_set(void);
void pp_audio_options_anim(void);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_audio_options_setup(void);
void pp_music_start_selected(s32 mode);
void pp_sync_entry_register(s32 arg0, s32 arg1);
SndCmdSlot * pp_snd_cmd_alloc(void);
void pp_snd_cmd_music_fade_post(s32 arg0);
void pp_snd_master_volume_queue(f32 blend, f32 amount, s32 first, s32 second);
void pp_pause_panel_setup(s32 kind);

#define AUDIO_DEBUG_MASK 0x7C03FFFEu   /* the debug flag bits that select the any_edge pad word and the exit to the game state */
#define AUDIO_TITLE_MASK 0x7C0000u     /* the debug flag bits of the modes that track the controller flag */

void pp_audio_options_input(void);

/* Posts a command block with kind 1 to the sound queue under the command lock. */
static void sound_cmd_post_kind1(void)
{
    SndCmdSlot *cmd;
    nat_lock_take(NAT_LOCK_SOUND);
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 1;
    nat_lock_give(NAT_LOCK_SOUND);
    nat_snd_cmd_send(cmd);
}

/* Starts the selected song: a sync entry for songs 0 to 11, song 12 is the sync entry 6 with debug flags or the selected music without. */
static void song_start(void)
{
    if (audio_options.song < 12) {
        pp_sync_entry_register(audio_options.song, 1);
    } else if (audio_options.song == 12) {
        if (gstate & AUDIO_DEBUG_MASK)
            pp_sync_entry_register(6, 1);
        else
            pp_music_start_selected(0);
    }
}

void pp_audio_options_input(void)
{
    u32 pad;
    s32 step;
    s32 row;
    s32 song;

    if (gstate & AUDIO_DEBUG_MASK)
        pad = any_edge;
    else
        pad = NAT_AT(pad_edge_latched, menu_player);
    if (audio_options.open == 0)
        pp_audio_options_setup();
    if (pad & 5) {
        pp_menu_input_sound_play(pad);
        audio_options.leave_state = 2;
    } else if (pad & 2) {
        if (audio_options.selected_row == 2) {
            sound_cmd_post_kind1();
            pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, options_back_amount, 1, 0);
            song_start();
        }
    } else if (pad & 3072) {
        step = (pad & 1024) ? -1 : 1;
        pp_menu_input_sound_updown(pad);
        row = audio_options.selected_row + step;
        audio_options.selected_row = row;
        if (row >= 4) {
            audio_options.selected_row = 0;
            row = 0;
        } else if (row < 0) {
            audio_options.selected_row = 3;
            row = 3;
        }
        if (row == 1 || row == 2) {
            pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, options_row_amount, 1, 0);
            song_start();
        }
    } else if (pad & 12288) {
        step = (pad & 4096) ? -1 : 1;
        pp_menu_input_sound_leftright(pad);
        switch (audio_options.selected_row) {
        case 0:
            options.sfx_volume = (s8)(options.sfx_volume + step);
            if (options.sfx_volume >= 11)
                options.sfx_volume = 0;
            else if (options.sfx_volume < 0)
                options.sfx_volume = 10;
            pp_snd_master_volume_queue((f32)options.sfx_volume / 1.0e1f, options_sfx_amount, 0, 1);
            break;
        case 1:
            options.music_volume = (s8)(options.music_volume + step);
            if (options.music_volume >= 11)
                options.music_volume = 0;
            else if (options.music_volume < 0)
                options.music_volume = 10;
            pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, options_music_amount, 1, 0);
            break;
        case 2:
            sound_cmd_post_kind1();
            song = audio_options.song + step;
            audio_options.song = song;
            if (song >= 14) {
                audio_options.song = 0;
                song = 0;
            } else if (song < 0) {
                song = 13;
                audio_options.song = 13;
            }
            audio_options.current_song = song;
            options.song = (s8)song;
            pp_snd_master_volume_queue((f32)options.music_volume / 1.0e1f, options_song_amount, 1, 0);
            song_start();
            break;
        case 3:
            options.music_mode = (s8)(options.music_mode == 0);
            pp_snd_cmd_music_fade_post((s32)options.music_mode);
            break;
        }
    }
    pp_audio_options_anim();
    if (gstate & AUDIO_TITLE_MASK) {
        if ((NAT_AT(pads, menu_player).connected == 0) != audio_options.controller_flag) {
            audio_options.controller_flag = (s8)(pads[menu_player].connected == 0);
            pp_audio_options_title_box_set();
        }
    }
    if (abort_flag != 0) {
        pp_audio_options_exit();
        if (gstate & AUDIO_DEBUG_MASK) {
            gstate_next = 4;
            return;
        }
        pp_pause_panel_setup(1);
        return;
    }
    if (audio_options.leave_state != 0) {
        pp_audio_options_exit();
        if (gstate & AUDIO_DEBUG_MASK) {
            gstate_next = 16;
            return;
        }
        pp_pause_panel_setup(1);
    }
}

PPRet pp_thunk_audio_options_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_input();
    return r;
}
const PPPortInfo pp_info_audio_options_input = { "audio_options_input", 0x800D7634u, "", 'v', 32, pp_thunk_audio_options_input, 'g' };
