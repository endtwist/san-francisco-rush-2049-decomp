/*
 * fe10_track — the SELECT TRACK screen handler (front-end state 0x80).
 *
 * fe_track_screen (0x8038E5DC) runs once per frame. It reads the pad (edge word, held word, repeat word), moves the track and venue cursors over the offered rows, applies the choice to the race
 * options and the game mode, confirms or backs out by setting the next game state, and honours the abort flag.
 *
 * ROM: 0x8038E5DC (3704 bytes)  fe_track_screen
 * ROM: 0x8038B940 (628 bytes)  fe_track_leave
 *
 * Native: the rows and models are the model's own (fe_ovl_track_rows, fe_ovl_track_venues, track_level_saves, the model banks' NlModel records), the race options are the
 * members of `options` (the 20 bytes from track_value to unk_28 are consecutive: race_option), the screen's cursor words are named model globals, the players' profiles are
 * players[i].handle_48 (the profile callees take the slot as an address and stay registry calls), and the screen's other functions (fe_track_setup, fe_track_frame,
 * fe_track_snd_stop, fe_track_snd_release, fe_track_venue_load, fe_track_venue_anim, fe_track_venue_draw, fe_track_light, fe_track_venue_ok) are called directly. The
 * stack residue the original's uninitialised read depended on is kept as the one frame word stack_residue writes.
 */
#include "runtime/pp_rt.h"
#include <stddef.h>
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_profile_blk.h"
#include "native/profile_types.h"
#include "native/nat_stage.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

#undef scene_node_release_one
#undef RemoveBlit
void scene_node_release_one(s16 index);
void RemoveBlit(Blit *blit);
void pp_scene_reset(void);
void pp_view_frame_quads_free(void);
void pp_view_record_reset(s16 arg0);
void pp_view_records_update(void);
void pp_heap_free_locked(u32 address);
s32 pp_res_record_find_by_name(const u8 *name, s8 first, s8 last, s8 complain);
s8 pp_pak_present_get(s32 port);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_play(s32 arg0);
void pp_set_next_game_state(s32 arg0);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_init_state_begin(const ProfileOwner *owner);

void fe_track_setup(void);
void fe_track_frame(void);
void fe_track_snd_stop(void);
void fe_track_snd_release(void);
void fe_track_venue_load(void);
void fe_track_venue_anim(void);
void fe_track_venue_draw(void);
void fe_track_light(s32 snap);
s32 fe_track_venue_ok(s32 venue);

void fe_track_leave(void);
void fe_track_screen(void);

/* the gfx-task busy-wait: interrupts run on the N64; the host hands hardware time on through the same hook the race load uses (game/race/race_load.c; set by the boot
 * runner / app) */
extern void (*race_load_spin_hook)(void);
static void gfx_wait(void)
{
    while (taskcount != 0) {
        if (!race_load_spin_hook)
            pp_fault("fe10: gfx task count != 0 and no host spin hook", 0);
        race_load_spin_hook();
    }
}

#define TRACK_ROWS 48          /* the screen's row records */
#define TRACK_VENUES 20        /* the venue models' records */
#define MODEL_SAVES 7          /* the saved first levels of the six row models and the heading */
#define NAME_TABLE_HEADING 0x13
#define GSTATE_RELEASE_MASK 0x7C03FFFEu
#define NO_NODE (-1)

/* the profile of player p: the slot address the profile callees take */
static u32 profile_of(s32 p) { return nat_map_n64(NAT_AT(players, p).handle_48); }

/* ---- 0x8038B940 ---------------------------------------------------------------------------------- */
/* Leave SELECT TRACK (the original saves none of s0..s7 / fp: every caller reloads them after the call): the 48 screen rows' scene nodes are released (while the game state has
 * a bit of GSTATE_RELEASE_MASK) and cleared, the shown venue is cleared, the screen blit and the frame quads go, the venue sound stops, the name object is released, the gfx tasks are
 * waited for; if the venue models are loaded: the 20 venue records' nodes are released, the gfx wait again, and for each of the six rows and the heading the saved first level of
 * its model is put back (the model found by the row's name, the level's texture / flags / distance / display list / vertices) and its two heap blocks freed; then the scene is
 * reset and the screen marked as not set up. */
void fe_track_leave(void)
{
    s32 i;

    for (i = 0; i != TRACK_ROWS; i++) {
        fe_ovl_track_rows_t *row = &NAT_AT(fe_ovl_track_rows, i);

        if ((s32)row->handle == NO_NODE)
            continue;
        if (gstate & GSTATE_RELEASE_MASK)
            scene_node_release_one((s16)row->handle);
        row->handle = 0xFFFFFFFFu;
    }
    track_objects_ready = 0;
    if (fe_ovl.track_select_blit != 0) {
        RemoveBlit((Blit *)nat_map_host(fe_ovl.track_select_blit));
        fe_ovl.track_select_blit = 0;
    }
    pp_view_frame_quads_free();
    fe_track_snd_stop();
    if (fe_ovl.track_select_name_object != NO_NODE) {
        scene_node_release_one((s16)fe_ovl.track_select_name_object);
        fe_ovl.track_select_name_object = NO_NODE;
    }
    gfx_wait();
    if (track_select_models_built != 0) {
        s32 k;

        for (i = 0; i != TRACK_VENUES; i++) {
            fe_ovl_track_venues_t *venue = &NAT_AT(fe_ovl_track_venues, i);

            if (venue->handle == NO_NODE)
                continue;
            scene_node_release_one((s16)venue->handle);
            venue->handle = NO_NODE;
        }
        gfx_wait();
        for (k = 0; k != 7; k++) {
            s32 idx = k < 6 ? k : NAME_TABLE_HEADING;
            s32 lang_id = (s8)(lang.unk_0_0 - 1);
            s32 id = pp_res_record_find_by_name(NAT_AT(track_venue_name, idx), 0, (s8)lang_id, 1);
            NlModelLevel *level = &NAT_AT(model_tabs, id >> 10).ptr[id & 0x3FF].level[0];
            const ModelLevelSave *save = &NAT_AT(track_level_saves, k);
            void **first = k < 6 ? (void **)&NAT_AT(track_dl_src, k) : (void **)&track_dl_block;
            void **second = k < 6 ? (void **)&NAT_AT(track_vertex_src, k) : (void **)&track_vertex_block;

            level->tex = save->tex;
            level->flags = save->flags;
            level->dist = save->dist;
            level->dl = save->dl;
            level->vtx = save->vtx;
            if (*first != NULL)
                pp_heap_free_locked(nat_map_n64(*first));
            *first = NULL;
            if (*second != NULL)
                pp_heap_free_locked(nat_map_n64(*second));
            *second = NULL;
            NAT_AT(track_venue_dl, k).dl = NULL;
            NAT_AT(track_venue_dl, k).verts = NULL;
        }
        track_select_models_built = 0;
    }
    pp_scene_reset();
    fe_ovl.track_select_set_up = 0;
}

/* the 20 option bytes track_value .. unk_28 (the race options, N64 offsets 0x15..0x28 of `options`) as the profile stores them */
#define RACE_OPTION_FIRST 0x15
#define RACE_OPTION_COUNT 0x14
_Static_assert(offsetof(options_t, unk_28) - offsetof(options_t, track_value) == RACE_OPTION_COUNT - 1, "the race options are consecutive bytes");
static s8 *race_option(u32 n64_offset)
{
    if (n64_offset < RACE_OPTION_FIRST || n64_offset >= RACE_OPTION_FIRST + RACE_OPTION_COUNT)
        pp_fault("race option index out of range", n64_offset);
    return &options.track_value + (n64_offset - RACE_OPTION_FIRST);
}

/* the 20 option bytes into the profile of player p: profile_option_set (profile, index, value) */
static void options_to_profile(s32 p)
{
    u32 k;

    for (k = 0x15; k != 0x29; k++)
        profile_option_set(profile_of(p), k & 0xFF, (s32)*race_option(k));
}

/* one option row: the byte stepped by d, wrapped low / high */
static void step_lohi(u32 off, s32 d, s32 lo_v, s32 hi_lim, s32 hi_v)
{
    /* v < 0 -> lo_v; v >= hi_lim -> hi_v */
    s8 *byte = race_option(off);
    s32 v;

    *byte = (s8)(*byte + d);
    v = *byte;
    if (v < 0)
        *byte = (s8)lo_v;
    else if (v >= hi_lim)
        *byte = (s8)hi_v;
}
static void step_pos(u32 off, s32 d, s32 lo_v, s32 hi_lim, s32 hi_v)
{
    /* v <= 0 -> lo_v; v >= hi_lim -> hi_v */
    s8 *byte = race_option(off);
    s32 v;

    *byte = (s8)(*byte + d);
    v = *byte;
    if (v <= 0)
        *byte = (s8)lo_v;
    else if (v >= hi_lim)
        *byte = (s8)hi_v;
}
static void option_toggle(u32 off)
{
    s8 *byte = race_option(off);

    *byte = *byte == 0 ? 1 : 0;
}
static void option_flip(u32 off)
{
    s8 *byte = race_option(off);

    *byte = (s8)(*byte ^ 1);
}

/* Stack residue (an uninitialised read the ROM depends on). 0x80092360 (frame 0x28) saves the caller's s0 at its sp + 0x14 = this function's sp - 0x14. 0x8038A820
 * (fe_track_venue_draw, frame 0x60), called later in the same frame at the same sp, builds a row colour in the word at its sp + 0x4C = the same slot and writes only bytes 0..2 of it on
 * most rows: the colour's last byte (alpha) is the low byte of this function's s0 at the sound call. In the ROM s0 holds the end pointer of the player-record loop (the player table
 * + 0x4C x players); a C port has no s0, so the slot is written here with that value (oracle: the up / down cases differ in exactly that byte without it). */
#define SCREEN_FRAME 0x78u
static void stack_residue(void)
{
    s32 humans = num_humans > 0 ? num_humans : 0;

    *nat_cell(NAT_FRAME_ADDR(SCREEN_FRAME, 0) - 0x14u) = nat_map_n64(&players[0]) + 0x4Cu * (u32)humans;
}

/* the row kind of the cursor row */
static s16 cursor_row_kind(void) { return NAT_AT(fe_ovl_track_select, track_row_cursor).row_kind; }

/* 0x8038E5DC (SELECT TRACK, state 0x80).
 * Entry: a state change while the screen runs (the latch != 1 and != the current state) requests 0x100 and returns; else the latch = 1. Set-up fe_track_setup while the screen is
 * not set up; per-frame fe_track_frame. A player whose profile's car record is gone (pak_present_get) -> leave, state 0x20. Link flag (abort) -> leave, state 4.
 * Edge word & 3 (A / B; not on OBSTACLE 1 (venue 5) unless attract): the edge sound, request 0x100 (car select), leave, every player's 20 option bytes into the profile. & 4 (START):
 * sound 0x26, leave, back to 0x4000 (CIRCUIT, game mode 3) or 0x40.
 * Held & 0x3080 (left / right): d = -1 (repeat & 0x1000) / 1 (& 0x2000) / 0; on rows that do not take it (CIRCUIT: the race index > 0 or row kind != 0x14; d = 0 and the stunt flag
 * is 0; mode 2 on a kind-2 row) nothing; else the left / right sound, d negated when the mirror byte is >= 2, and the row kind (0..20) steps its option (row 0: the venue, skipping
 * those fe_track_venue_ok rejects, then the 20 option bytes from the profile and the snap flag unless attract; rows 1..20: the race options, d = 0 restores the default), then
 * init_state_begin and player 1's 20 option bytes into the profile. Else up / down (repeat 0x400 / 0x800; not on OBSTACLE 1 unless attract): sound 0x28 / 0x27, cursor -1 / +1
 * wrapping over the row count. Then the visible window follows the cursor (cursor - 1 .. cursor - 2, at most count - 4, at least 0); the circuit flag = (CIRCUIT and the race index == 0
 * and the row kind is 0x14). When the venue changed: the target venue and the shown venue = venue, and each player's profile records it (profile_track_set (profile, game mode, index):
 * modes 0..2 tracks 0..5, mode 4 stunt arenas 14..17 -> 0..3, mode 6 battle arenas 6..13 -> 0..7). Then fe_track_venue_anim, fe_track_venue_draw, fe_track_light (0),
 * view_record_reset (1), view_records_update. */
void fe_track_screen(void)
{
    u32 st0 = gstate_latch;
    int window_done = 0;
    u32 edge;
    s32 p;

    if (st0 != 1) {
        if (gstate != st0) {
            pp_set_next_game_state(0x100);
            return;
        }
        gstate_latch = 1;
    }
    if (fe_ovl.track_select_set_up == 0)
        fe_track_setup();
    fe_track_frame();
    for (p = 0; p < num_humans; p++) {
        const PakNoteHandle *note_handle = NAT_AT(players, p).handle_48->object->note;

        if (note_handle == NULL)
            continue;
        if (pp_pak_present_get(note_handle->note->port) != 0) {
            fe_track_leave();
            pp_set_next_game_state(0x20);
            return;
        }
    }
    if (abort_flag != 0) {
        fe_track_leave();
        pp_set_next_game_state(4);
        return;
    }
    edge = any_edge;
    if ((edge & 3) && (unk_80156994 != 0 || track_index != 5)) {
        pp_menu_input_sound_play((s32)edge);
        pp_set_next_game_state(0x100);
        fe_track_leave();
        for (p = 0; p < num_humans; p++)
            options_to_profile(p);
        return;
    }
    if (edge & 4) {
        pp_snd_play(0x26, 0, 1, 0);
        fe_track_leave();
        pp_set_next_game_state(game_mode == 3 ? 0x4000 : 0x40);
        return;
    }
    if (any_cur & 0x3080u) {
        u32 rep = any_repeat;
        s32 d = (rep & 0x1000) ? -1 : (rep & 0x2000) ? 1 : 0;
        s32 mode = game_mode;
        int skip;
        u32 row_kind;

        if (mode == 3 && (circuit.race_index > 0 || cursor_row_kind() != 0x14))
            skip = 1;
        else if (d == 0 && track_list_moving == 0)
            skip = 1;
        else
            skip = mode == 2 && cursor_row_kind() == 2;
        if (skip) {
            window_done = 1;
        } else {
            pp_menu_input_sound_leftright((s32)rep);
            if (mirror_c >= 2)
                d = -d;
            row_kind = (u16)cursor_row_kind();
            switch (row_kind < 21 ? row_kind : 21) {
            case 0:
                if (d == 0)
                    break;
                track_carousel_index = (s16)(track_carousel_index + d);
                if (track_carousel_index < 0)
                    track_carousel_index = (s16)(track_carousel_count - 1);
                else if (track_carousel_index >= track_carousel_count)
                    track_carousel_index = 0;
                do {
                    track_index = (s8)(track_index + d);
                    if (track_index < 0)
                        track_index = 0x12;
                    else if (track_index >= 0x13)
                        track_index = 0;
                } while (fe_track_venue_ok((s32)track_index) == 0);
                {
                    u32 k;

                    for (k = 0x15; k != 0x29; k++)
                        *race_option(k) = (s8)(u8)profile_option_get(profile_of(0), k & 0xFF);
                }
                if (unk_80156994 == 0)
                    fe_ovl.track_select_snap_rows = 1;
                break;
            case 1:  if (d) step_lohi(0x19, d, 1, 2, 0); else *race_option(0x19) = 0; break;
            case 2:  if (d) step_pos(0x15, d, 8, 9, 1); else *race_option(0x15) = 3; break;
            case 3:  if (d) step_lohi(0x20, d, 2, 3, 0); else *race_option(0x20) = 0; break;
            case 4:  if (d) option_toggle(0x21); else *race_option(0x21) = 0; break;
            case 5:  if (d) step_pos(0x22, d, 100, 101, 1); else *race_option(0x22) = 0x45; break;
            case 6:  if (d) step_pos(0x23, d, 20, 21, 1); else *race_option(0x23) = 5; break;
            case 7:  if (d) step_pos(0x24, d, 50, 51, 1); else *race_option(0x24) = 30; break;
            case 8:  if (d) option_toggle(0x25); else *race_option(0x25) = 0; break;
            case 9:
                if (d) {
                    s32 v;

                    options.battle_kill_limit = (s8)(options.battle_kill_limit + d * 5);
                    v = options.battle_kill_limit;
                    if (v < 5)
                        options.battle_kill_limit = 50;
                    else if (v >= 51)
                        options.battle_kill_limit = 5;
                } else
                    options.battle_kill_limit = 10;
                break;
            case 10: if (d) step_pos(0x27, d, 20, 21, 1); else *race_option(0x27) = 8; break;
            case 11: if (d) option_flip(0x28); else *race_option(0x28) = 0; break;
            case 12:
                if (d)
                    option_flip(0x1B);
                else
                    *race_option(0x1B) = 0;
                fe_track_snd_release();
                fe_track_venue_load();
                fe_ovl.track_select_phase = 1.0f - fe_ovl.track_select_phase;
                break;
            case 13:
                if (d) {
                    if ((NAT_AT(players, 0).cur & 0x3C000u) == 0x3C000u)
                        *race_option(0x1C) = 2;
                    else
                        option_toggle(0x1C);
                } else
                    *race_option(0x1C) = 0;
                fe_track_snd_release();
                fe_track_venue_load();
                break;
            case 14: if (d) step_lohi(0x1D, d, 3, 4, 0); else *race_option(0x1D) = 0; break;
            case 15: if (d) step_lohi(0x1E, d, 4, 5, 0); else *race_option(0x1E) = 0; break;
            case 16: if (d) step_lohi(0x17, d, 3, 4, 0); else *race_option(0x17) = 1; break;
            case 17:
                if (d) {
                    s32 v;

                    options.extra_cars = (s8)(options.extra_cars + d);
                    v = options.extra_cars;
                    if (v >= 6)
                        options.extra_cars = 0;
                    else if (v < 0)
                        options.extra_cars = 5;
                } else
                    options.extra_cars = 5;
                break;
            case 18: if (d) step_lohi(0x18, d, 5, 6, 0); else *race_option(0x18) = 2; break;
            case 19: if (d) step_lohi(0x1A, d, 2, 3, 0); else *race_option(0x1A) = 2; break;
            case 20:
                if (d)
                    option_flip(0x1F);
                else
                    *race_option(0x1F) = 0;
                if (game_mode == 3) {
                    ProfileBlock *data = pb_data(NAT_AT(players, unk_801543D4).handle_48->object);

                    *pb_at(data, 0x6F9, 1) = (u8)*race_option(0x1F);
                }
                break;
            default:
                break;
            }
            pp_init_state_begin(unk_801543D4 < 4 ? nat_profile_owner_view(nat_map_n64(players[unk_801543D4].handle_48)) : NULL);
            options_to_profile(0);
        }
    } else {
        u32 rep = any_repeat;

        if (rep & 0x400) {
            if (unk_80156994 != 0 || track_index != 5) {
                pp_snd_play(0x28, 0, 1, 0);
                stack_residue();
                track_row_cursor = (s16)(track_row_cursor - 1);
                if (track_row_cursor < 0)
                    track_row_cursor = (s16)(track_row_count - 1);
            }
        } else if (rep & 0x800) {
            if (unk_80156994 != 0 || track_index != 5) {
                pp_snd_play(0x27, 0, 1, 0);
                stack_residue();
                track_row_cursor = (s16)(track_row_cursor + 1);
                if (track_row_cursor >= track_row_count)
                    track_row_cursor = 0;
            }
        }
    }
    if (!window_done) {
        s32 cur = track_row_cursor;
        s32 cnt = track_row_count;
        s32 first = track_row_top;

        if (cur - 1 < first) {
            track_row_top = (s16)(cur - 1);
            first = track_row_top;
        }
        if (first < cur - 2) {
            track_row_top = (s16)(cur - 2);
            first = track_row_top;
        }
        if (cnt - 4 < first) {
            track_row_top = (s16)(cnt - 4);
            first = track_row_top;
        }
        if (first < 0)
            track_row_top = 0;
    }
    {
        s32 venue = track_index;
        u32 f = game_mode != 3;

        if (!f) {
            f = circuit.race_index == 0;
            if (f)
                f = cursor_row_kind() == 0x14;
        }
        unk_803BA908 = (u8)f;
        if (track_list_venue != venue) {
            track_select_target_venue = (u32)venue;
            track_list_venue = (s16)venue;
            for (p = 0; p < num_humans; p++) {
                u32 mode = (u32)game_mode;
                s32 v = track_index;
                s32 lo;
                s32 hi;

                if (mode >= 7)
                    continue;
                switch (mode) {
                case 0: case 1: case 2: lo = 0; hi = 6; break;
                case 4: lo = 14; hi = 18; break;
                case 6: lo = 6; hi = 14; break;
                default: continue;
                }
                if (v < lo || v >= hi)
                    continue;
                profile_track_set(profile_of(p), mode, (u32)(v - lo) & 0xFF);
            }
        }
    }
    fe_track_venue_anim();
    fe_track_venue_draw();
    fe_track_light(0);
    pp_view_record_reset(1);
    pp_view_records_update();
}
