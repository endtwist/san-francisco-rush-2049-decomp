/*
 * boot_frontend — front-end overlay (image A) functions on the boot path.
 *
 * Image A is the front-end code overlay (ROM pointer at 0x8002B020, loaded at
 * 0x8038A400). The functions here are hand-ported from the ROM in the order the boot
 * reaches them: fe_startup_screen (front-end state 2, the start-up screen), fe_pak_check_screen
 * (state 0x40000000, the title) with its "press start" text callback, fe_after_title
 * (state 4, the screen after the title) with its box callback, fe_menu_row_enabled (is
 * main-menu row `row` enabled), fe_menu_sequence (a button-sequence matcher) and fe_main_menu
 * (state 0x10, the main menu). They are registered through boot_overlay_add(.., 1), so they
 * run only while image A is resident (the battle overlay shares the addresses).
 * boot_frontend_install registers them.
 *
 * Native: the overlay data is the model's (heap_types.spec): the start-up screen's jingle handle / started flag /
 * blit descriptors (startup_*), the title's choice, pak count, blit descriptor and music handle (title_*), the
 * after-title screen's blit descriptors, started flag, music handle and flag (after_title_*), the menu's rows
 * (menu_rows, menu_row_enabled, fe_ovl.main_menu_max_players) and the cheat code table the sequence matcher reads
 * (cheat_seq). The language table strings are read with nat_str_entry. Frame slots are locals. The text, pak,
 * sound and scene node callees are called directly with typed arguments; the callees that still take a record
 * by its N64 address (NewMultiBlit with a blit descriptor) get nat_map_n64 of the typed object, and
 * viScheduleTick has only its boot adapter (a registry call).
 *
 * ROM: 0x8039A2A0  fe_startup_screen
 * ROM: 0x803A6A28  fe_startup_text
 * ROM: 0x8038A400  fe_pak_check_screen
 * ROM: 0x803AF744  fe_pak_check_text
 * ROM: 0x8038F454  fe_after_title
 * ROM: 0x803AE51C  fe_after_title_text
 * ROM: 0x8038F744  fe_menu_row_enabled
 * ROM: 0x8038F648  fe_menu_sequence
 * ROM: 0x80390418  fe_main_menu
 */
#include "boot.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "native/nat_bounds.h"
#include "native/nat_dispatch.h"
#include "render/rdl_text.h"
#include "rom_calls.h"
#undef RemoveBlit
#undef scene_node_release_one
#undef controller_and_player_input_clear

void fe_menu_enter(void);
void fe_menu_update(void);
s32 fe_menu_row_enabled(s32 row);
s32 fe_menu_sequence(void);

void pp_pak_system_init(s32 mode);
void pp_pak_poll(s32 unused, s32 quiet);
s32 pp_pak_bytes_to_pages(s32 arg0);
s8 pp_pak_enabled_get(s32 port);
s8 pp_pak_state_byte5_get(s32 port);
s8 pp_pak_state_byte6_get(s32 port);
u32 pp_pak_free_pages(s32 port);
s32 pp_pak_free_notes_count(s32 i);
void pp_player_state_set(s32 player, s32 value);
void pp_player_mode_set(s32 player, s32 value);
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_snd_cmd_post_music_stop(void);
void pp_snd_cmd_post_stop_all(void);
void pp_exit_game_hook(void);
void pp_menu_input_sound_play(s32 arg0);
void pp_menu_input_sound_updown(s32 arg0);
void pp_menu_input_sound_leftright(s32 arg0);
void pp_set_next_game_state(s32 arg0);
s32 pp_viDeadlinePassed(void);
void RemoveBlit(Blit *blit);
void scene_node_release_one(s16 index);
void controller_and_player_input_clear(void);
void pp_view_frame_quads_free(void);
void pp_speed_mode0_wrapper(f32 blend, f32 amount);
void pp_sync_entry_register(s32 arg0, s32 arg1);
void pp_text_depth_set(f32 value);
void pp_text_mode_set(u32 first, u32 second);
s32 pp_font_size_set(s32 sel);
void pp_text_color_set(s32 mode);
s8 pp_text_spacing_set(s8 value);
void pp_text_char_spacing_set(s16 a);
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);
void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArg *args);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);
s16 pp_text_line_height(void);

/* the ROM address of the pak error callback the start-up screen installs (the dispatch table of native/nat_dispatch.h) */
static const u32 pak_error_roms[] = { 0, NAT_PAK_ERROR_TARGETS(NAT_DISPATCH_ROMS) };

#define MENU_ROW_COUNT 10
#define MENU_RECORDS 18

/* the language table string at byte offset `off` (a table entry names it) */
static const u8 *lang_str(u32 off) { return nat_str_entry(lang_text.strs, off); }

/* 0x8039A2A0 (fe_screen_dispatch, front-end state 2): the start-up screen.
 * First pass: remember whether any of the four pads holds button bit 0 (the per-pad "held" words),
 * install the screen callback (the pak error box), start the pak poll (1, 0), mark the pak system
 * started and the first pass done; if a button was held, skip ahead: the pages a profile needs
 * (pak_bytes_to_pages (0x810)), request state 0x04000000. Later passes: start the jingle (blit handle
 * startup_jingle, started flag) and a 3 s deadline; when it has passed (or the screen was left once
 * and a pad pressed an edge bit) stop the jingle and request state 0x40000000 (first time)
 * or 4. */
void fe_startup_screen(void)
{
    u32 req;

    if (unk_80149794 == 0) {
        u32 held = (p1_cur_words[0] & 1) != 0;
        s8 h;

        held |= (p1_cur_words[1] & 1) != 0;
        held |= (p1_cur_words[2] & 1) != 0;
        held |= (p1_cur_words[3] & 1) != 0;
        pp_pak_system_init((s32)pak_error_roms[NAT_PE_PAK_ERROR_BOX]);
        pp_pak_poll(1, 0);
        if (unk_801497C4 == 0) unk_801497C4 = 1;
        h = (s8)held;
        unk_80149794 = 1;
        if (h != 0) {
            ghost_entry_pages = (u8)pp_pak_bytes_to_pages(0x810);
            pp_set_next_game_state(0x04000000);
            return;
        }
    }
    if (startup_jingle_started == 0) {
        startup_jingle = NewMultiBlit(0, 0, nat_map_n64(startup_blits), 2);
        startup_jingle_started = 1;
        viScheduleTick(3.0f);
    }
    if (pp_viDeadlinePassed() == 0) {
        if (screen.left_once == 0) return;
        if ((any_edge & 7) == 0) return;
    }
    if (startup_jingle != 0) {
        RemoveBlit((Blit *)nat_map_host(startup_jingle));
        startup_jingle = 0;
    }
    startup_jingle_started = 0;
    req = screen.left_once != 0 ? 4u : 0x40000000u;
    pp_set_next_game_state((s32)req);
    screen.left_once = 1;
}

/* 0x803A6A28 (an object draw callback, called indirectly by the object draw
 * pass): the start-up screen's text layer: begin (depth 0, font 0, spacing 0,
 * character spacing 2, mode (1, 1), colour 1), the wrapped box (160, 165, 288, 110, page -1,
 * 0 lines skipped, the language string +0x3A8), when pad 1 holds exactly 0x3C000 the version line
 * (text_printf (210, 30, version_format, build date, build time)), when the Expansion Pak flag
 * is set the line at the language string +0x398 (160, 10), then end (mode (0, 3), spacing 1,
 * character spacing -1, depth -1.0). Returns 1. */
s32 fe_startup_text(u32 obj)
{
    (void)obj;
    pp_text_depth_set(0.0f);
    (void)pp_font_size_set(0);
    (void)pp_text_spacing_set(0);
    pp_text_char_spacing_set(2);
    pp_text_mode_set(1, 1);
    pp_text_color_set(1);
    pp_text_draw_wrapped(0xA0, 0xA5, 0x120, 0x6E, -1, 0, (u8 *)lang_str(0x3A8));
    if (p1_cur_words[0] == 0x3C000u) {
        RdlArg args[3];

        pp_text_color_set(0xE);
        args[0].k = 'i';
        args[0].v.i = (s32)build_date;
        args[1].k = 'i';
        args[1].v.i = (s32)build_time;
        args[2].k = 0;
        args[2].v.i = 0;
        pp_text_printf(0xD2, 0x1E, version_format, args);
    }
    if (unk_80156994 != 0) {
        pp_text_color_set(0xE);
        pp_text_draw(0xA0, 0xA, lang_str(0x398));
    }
    pp_text_mode_set(0, 3);
    (void)pp_text_spacing_set(1);
    pp_text_char_spacing_set(-1);
    pp_text_depth_set(-1.0f);
    return 1;
}

/* leaving the title: stop the music, the pages a profile needs, request state 0x04000000 (choice set) or 4 */
static void title_leave(void)
{
    if (title_music != 0) {
        RemoveBlit((Blit *)nat_map_host(title_music));
        title_music = 0;
    }
    ghost_entry_pages = (u8)pp_pak_bytes_to_pages(0x810);
    pp_set_next_game_state(title_choice != 0 ? 0x04000000 : 4);
}

/* 0x8038A400 (fe_screen_dispatch, front-end state 0x40000000): the title
 * ("press start") screen. Needs a connected pad (the four pad records, byte 0 =
 * connected); per controller 0..3 that is usable (pak enabled, byte 5 and byte 6 of its state clear) count it
 * (-> title_pak_count) and leave at once if the pak has the pages a profile needs and a free note
 * (pak_free_notes_count). With a usable controller (or the first time, title_seen == 0)
 * start the title music (blit handle title_music) and reset the players (player_state_set / player_mode_set
 * (-1, 1)); buttons any_edge & 0xC00 toggle title_choice (menu input sound on them); & 3
 * (A / START) -> menu input sound and leave. Leaving: title_leave. */
void fe_pak_check_screen(void)
{
    s32 pad;
    u32 n;
    u32 cnt;
    u32 c;
    u32 b;

    if (title_music == 0) {
        title_choice = 0;
        unk_80116DB4 = 0;
    }
    if (ghost_refs_a.first != NULL) {
        title_leave();
        return;
    }
    pad = 0;
    while (pads[pad].connected == 0) {
        pad++;
        if (!(pad < 4)) break;
    }
    if (!(pad < 4)) {
        title_leave();
        return;
    }
    n = 0;
    for (c = 0; c != 4; c++) {
        u32 have;
        u32 need;

        if (pp_pak_enabled_get((s32)c) == 0) continue;
        if (pp_pak_state_byte5_get((s32)c) != 0) continue;
        if (pp_pak_state_byte6_get((s32)c) != 0) continue;
        n++;
        have = pp_pak_free_pages((s32)c);
        need = (u32)pp_pak_bytes_to_pages(0x810);
        if (have < need) continue;
        if (pp_pak_free_notes_count((s32)c) != 0) {
            title_leave();
            return;
        }
    }
    title_pak_count = (u8)n;
    cnt = n & 0xFF;
    if ((s32)cnt <= 0 && unk_80116DB4 != 0) {
        title_leave();
        return;
    }
    if (title_music == 0) {
        title_music = NewMultiBlit(0, 0, nat_map_n64(&title_blit), 1);
        pp_player_state_set(-1, 1);
        pp_player_mode_set(-1, 1);
        cnt = title_pak_count;
    }
    if ((s32)cnt <= 0) {
        b = any_edge;
        title_choice = 0;
    } else {
        b = any_edge;
        if (b & 0xC00) {
            pp_menu_input_sound_updown((s32)b);
            title_choice = (s8)(title_choice == 0);
            b = any_edge;
        }
    }
    if ((b & 3) == 0) return;
    pp_menu_input_sound_play((s32)b);
    title_leave();
}

/* 0x803AF744 (object draw callback of the title screen): the "press start"
 * box. Language table T. text_sprintf into a 256-byte buffer
 * (title_pak_format; T+0x264 with a usable controller (title_pak_count > 0) else
 * T+0x260, T+0x268, T+0x160, T+0x168, the pages a profile needs, T+0x158), drawn by
 * the wrapped box (160, 90, 300, 220, -1, 0); then the two option lines
 * T+0x3B0 / T+0x270 (the second only with a usable controller) at y =
 * 200 - 3 * the line height, the selected one (title_choice) in style
 * 0xB / colour 1, the other 0xA / 0x16, offset by one pixel. Returns 1. */
s32 fe_pak_check_text(u32 obj)
{
    u8 buf[0x100];
    RdlArg args[7];
    const u8 *a2;
    s32 need;
    s32 line;
    s32 base;
    s8 tg;

    (void)obj;
    memset(buf, 0, sizeof buf);
    nat_local_addr(buf, sizeof buf);
    pp_text_depth_set(0.0f);
    pp_text_mode_set(1, 1);
    (void)pp_font_size_set(0xB);
    pp_text_color_set(1);
    a2 = title_pak_count > 0 ? lang_str(0x264) : lang_str(0x260);
    need = pp_pak_bytes_to_pages(0x810);
    args[0].k = 'p'; args[0].v.p = a2;
    args[1].k = 'p'; args[1].v.p = lang_str(0x268);
    args[2].k = 'p'; args[2].v.p = lang_str(0x160);
    args[3].k = 'p'; args[3].v.p = lang_str(0x168);
    args[4].k = 'i'; args[4].v.i = need;
    args[5].k = 'p'; args[5].v.p = lang_str(0x158);
    args[6].k = 0; args[6].v.i = 0;
    pp_text_sprintf(buf, title_pak_format, args);
    pp_text_draw_wrapped(0xA0, 0x5A, 0x12C, 0xDC, -1, 0, buf);
    line = pp_text_line_height();
    base = 200 - line * 3;
    tg = title_choice;
    (void)pp_font_size_set(tg ? 0xB : 0xA);
    tg = title_choice;
    pp_text_color_set(tg ? 1 : 0x16);
    tg = title_choice;
    {
        s32 y = base - (tg ? 0 : 1);

        pp_text_draw(0xA0, (s16)y, lang_str(0x3B0));
    }
    if (title_pak_count > 0) {
        s32 y;

        tg = title_choice;
        (void)pp_font_size_set(tg ? 0xA : 0xB);
        tg = title_choice;
        pp_text_color_set(tg ? 0x16 : 1);
        tg = title_choice;
        y = base - (tg ? 1 : 0) + line;
        pp_text_draw(0xA0, (s16)y, lang_str(0x270));
    }
    pp_text_mode_set(0, 3);
    pp_text_depth_set(-1.0f);
    nat_local_release(buf);
    return 1;
}

/* 0x8038F454 (fe_screen_dispatch, front-end state 4): the screen after the
 * title. Entered from another state (gstate_latch != 1, != the current state)
 * it requests state 0x10 at once. Otherwise: the screen flag = -1, the visits are
 * counted (up to 2); on first entry the music (blit descriptors after_title_blits, handle
 * after_title_music, started flag) and a 5 s deadline, the two flags
 * link_flag_a / abort_flag cleared together, the input cleared. Button bit 0 of
 * any_edge: stop the music, snd_play (0x4F, 0, 1, 0), player 1's port = 0,
 * the port of the other three players = 5, state 0x10.
 * Deadline passed: stop the music, state 8 (attract). */
void fe_after_title(void)
{
    u32 v0 = gstate_latch;

    if (v0 != 1) {
        if (gstate != v0) {
            pp_set_next_game_state(0x10);
            return;
        }
        gstate_latch = 1;
    }
    if (after_title_flag != -1) after_title_flag = -1;
    {
        s8 c = (s8)unk_80149774.unk_0;

        if (c < 2) {
            after_title_flag = -1;
            unk_80149774.unk_0 = (u8)(c + 1);
        }
    }
    if (after_title_started == 0) {
        after_title_music = NewMultiBlit(0, 0, nat_map_n64(after_title_blits), 3);
        viScheduleTick(5.0f);
        after_title_started = 1;
        if (unk_801461F8 != 0 && abort_flag != 0) {
            unk_801461F8 = 0;
            abort_flag = 0;
        }
        controller_and_player_input_clear();
    }
    if (any_edge & 1) {
        s32 i;

        if (after_title_flag != -1) after_title_flag = -1;
        if (after_title_music != 0) {
            RemoveBlit((Blit *)nat_map_host(after_title_music));
            after_title_music = 0;
        }
        after_title_started = 0;
        (void)pp_snd_play(0x4F, 0, 1, 0);
        players[0].port = 0;
        for (i = 1; i != 4; i++)
            players[i].port = 5;
        pp_set_next_game_state(0x10);
        return;
    }
    if (pp_viDeadlinePassed() == 0) return;
    if (after_title_music != 0) {
        RemoveBlit((Blit *)nat_map_host(after_title_music));
        after_title_music = 0;
    }
    after_title_started = 0;
    pp_set_next_game_state(8);
}

/* 0x803AE51C (object draw callback of state 4): one box. The notice flag == 1:
 * style 0xD, colour 0x16, the wrapped box (160, 190, 320, 110, -1, 0, after_title_text); else style 0xB / 0x16, box
 * (160, 185, 320, 110, -1, 0, the language string +0x80) and the line +0x3AC at (160, 205) in colour 0 /
 * style 0xC. Returns 1. */
s32 fe_after_title_text(u32 obj)
{
    (void)obj;
    pp_text_depth_set(0.0f);
    pp_text_mode_set(1, 1);
    if (unk_801613E8 == 1) {
        (void)pp_font_size_set(0xD);
        pp_text_color_set(0x16);
        pp_text_draw_wrapped(0xA0, 0xBE, 0x140, 0x6E, -1, 0, after_title_text);
    } else {
        const u8 *str;

        (void)pp_font_size_set(0xB);
        pp_text_color_set(0x16);
        str = lang_str(0x80);
        pp_text_draw_wrapped(0xA0, 0xB9, 0x140, 0x6E, -1, 0, (u8 *)str);
        pp_text_color_set(0);
        (void)pp_font_size_set(0xC);
        pp_text_draw(0xA0, 0xCD, lang_str(0x3AC));
    }
    pp_text_mode_set(0, 3);
    pp_text_depth_set(-1.0f);
    return 1;
}

/* 0x8038F744 (row): is main-menu row `row` enabled? menu_row_enabled[row] (s8);
 * row 7 also needs the held bit 0x100 of any_cur; row 6 is the cheat menu flag. */
s32 fe_menu_row_enabled(s32 row)
{
    s8 v = NAT_AT(menu_row_enabled, row);

    if (row == 7 && !(any_cur & 0x100)) v = 0;
    if (row == 6) v = cheat_menu_on;
    return v;
}

/* 0x8038F648: a button-sequence matcher (sequence table cheat_seq: count byte at +0, per step "must press" at
 * +0x54 / "must hold" at +4 words; position cheat_step, 1 s window code_deadline against the elapsed time
 * timer_sec). 1 when the last step was entered. */
s32 fe_menu_sequence(void)
{
    const u32 *tab = (const u32 *)cheat_seq;
    u32 pos;
    u32 press;
    u32 hold;
    u32 pressed;
    u32 other;
    u32 held;

    if (tab == NULL) return 0;
    pos = cheat_step;
    if (pos != 0 && code_deadline <= timer_sec) {
        cheat_step = 0;
        pos = 0;
    }
    press = tab[0x15 + pos];
    hold = tab[1 + pos];
    pressed = any_edge;
    other = ~(press | hold);
    if (other & pressed) { cheat_step = 0; return 0; }
    held = any_cur;
    if ((held & hold) != hold) return 0;
    if ((pressed & press) != press) return 0;
    if (other & held) return 0;
    code_deadline = timer_sec + 1.0f;
    cheat_step = pos + 1;
    if (pos + 1 != (tab[0] >> 24)) return 0;
    return 1;
}

static void menu_sounds_off(void)
{
    s32 r;

    if (menu_obj != 0) {
        RemoveBlit((Blit *)nat_map_host(menu_obj));
        menu_obj = 0;
    }
    pp_view_frame_quads_free();
    for (r = 0; r != MENU_RECORDS; r++) {
        s32 h = menu_rows[r].handle;

        if (h != -1) {
            scene_node_release_one((s16)h);
            menu_rows[r].handle = -1;
        }
    }
    menu_rec_end = 0;
}

static void menu_next_enabled(u32 dir)
{
    s32 r;

    do {
        if (dir) {
            r = (s32)menu_sel + 1;
            menu_sel = (u32)r;
            if (!(r < MENU_ROW_COUNT)) { menu_sel = 0; r = 0; }
        } else {
            r = (s32)menu_sel - 1;
            menu_sel = (u32)r;
            if (r < 0) { menu_sel = 9; r = 9; }
        }
    } while (fe_menu_row_enabled(r) == 0);
}

/* 0x80390418 (fe_screen_dispatch, front-end state 0x10): the main menu.
 * Selected row menu_sel (0..9, disabled rows skipped), connected-player
 * count main_menu_max_players (leading connected pads) bounds the player count
 * num_humans (Z / START-row buttons 0x1000 / 0x2000 step it while row
 * 0 is selected), A/B/C-up (pressed bits 1, 2, 4) confirm (menu_action = 1 /
 * 1 / 2), D-pad 0x400 / 0x800 move. Confirm 1 -> the row's state request
 * (0x20, 0x2000, 0x200, 0x800, 0x1000, -, 0x08000000,
 * 0x10000000, -, row 9 = the object set-up music stop / stop all / exit game hook), confirm 2 -> state 4; abort_flag
 * set -> state 4. Entered from another state: (non-race states with the song < 13) the speed
 * set-up (music volume / 10, main_menu_exit_blend), sync_entry_register (6, 1),
 * then state 0x20. */
void fe_main_menu(void)
{
    u32 v0;
    u32 b;
    s32 pad;

    if (abort_flag == 0) unk_801461F8 = 1;
    v0 = gstate_latch;
    if (v0 != 1) {
        if (gstate != v0) {
            if ((v0 & 0x007C0000u) == 0 && options.song < 0xD) {
                f32 a = (f32)options.music_volume / 10.0f;

                pp_speed_mode0_wrapper(a, main_menu_exit_blend);
                pp_sync_entry_register(6, 1);
            }
            pp_set_next_game_state(0x20);
            return;
        }
        gstate_latch = 1;
    }
    if (menu_ready == 0) fe_menu_enter();
    if (fe_menu_row_enabled((s32)menu_sel) == 0) menu_next_enabled(1);
    fe_ovl.main_menu_max_players = 0;
    for (pad = 0; pad < 4; pad++) {
        if (pads[pad].connected != 1) break;
        fe_ovl.main_menu_max_players = fe_ovl.main_menu_max_players + 1;
    }
    {
        s32 n = (s32)fe_ovl.main_menu_max_players;

        if (n < num_humans) num_humans = (s16)(n > 0 ? n : 1);
    }
    b = any_edge;
    if (b & 1) {
        pp_menu_input_sound_play((s32)b);
        menu_sel = 0;
        menu_action = 1;
    } else if (b & 2) {
        pp_menu_input_sound_play((s32)b);
        menu_action = 1;
    } else if (b & 4) {
        pp_menu_input_sound_play((s32)b);
        menu_action = 2;
    } else if (b & 0x1000) {
        pp_menu_input_sound_leftright((s32)b);
        if (menu_sel == 0) {
            num_humans = (s16)(num_humans - 1);
            if (num_humans <= 0) num_humans = (s16)fe_ovl.main_menu_max_players;
        }
    } else if (b & 0x2000) {
        pp_menu_input_sound_leftright((s32)b);
        if (menu_sel == 0) {
            s32 n = (s32)fe_ovl.main_menu_max_players;

            num_humans = (s16)(num_humans + 1);
            if (n < num_humans) num_humans = 1;
        }
    } else if (b & 0x400) {
        pp_menu_input_sound_updown((s32)b);
        menu_next_enabled(0);
    } else if (b & 0x800) {
        pp_menu_input_sound_updown((s32)b);
        menu_next_enabled(1);
    }
    fe_menu_update();
    if (abort_flag != 0) {
        menu_sounds_off();
        menu_ready = 0;
        pp_set_next_game_state(4);
    } else if (menu_action != 0) {
        u32 c;

        menu_sounds_off();
        c = menu_action;
        menu_ready = 0;
        if (c == 1) {
            u32 row = menu_sel;

            if (row < MENU_ROW_COUNT) {
                switch (row) {
                case 0: pp_set_next_game_state(0x20); break;
                case 1: pp_set_next_game_state(0x2000); break;
                case 2: pp_set_next_game_state(0x200); break;
                case 3: pp_set_next_game_state(0x800); break;
                case 4: pp_set_next_game_state(0x1000); break;
                case 6: pp_set_next_game_state(0x08000000); break;
                case 7: pp_set_next_game_state(0x10000000); break;
                case 9:
                    pp_snd_cmd_post_music_stop();
                    pp_snd_cmd_post_stop_all();
                    pp_exit_game_hook();
                    break;
                default: break;   /* rows 5 and 8: no action */
                }
            }
        } else if (c == 2) {
            pp_set_next_game_state(4);
        }
        menu_action = 0;
    }
    if (cheat_menu_on == 0) cheat_menu_on = (s8)fe_menu_sequence();
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_startup(const PPArg *a) { RET0; (void)a; fe_startup_screen(); return r; }

static PPRet t_text(const PPArg *a) { RET0; r.i = (u32)fe_startup_text(a[0].v.i); return r; }
static PPRet t_title(const PPArg *a) { RET0; (void)a; fe_pak_check_screen(); return r; }
static const PPPortInfo fe_803A6A28 = { "fe_startup_text", 0x803A6A28u, "i", 'i', 32, t_text, 'h' };
static const PPPortInfo fe_8038A400 = { "fe_pak_check_screen", 0x8038A400u, "", 'v', 32, t_title, 'h' };
static PPRet t_ttext(const PPArg *a) { RET0; r.i = (u32)fe_pak_check_text(a[0].v.i); return r; }
static const PPPortInfo fe_803AF744 = { "fe_pak_check_text", 0x803AF744u, "i", 'i', 32, t_ttext, 'h' };
static PPRet t_after(const PPArg *a) { RET0; (void)a; fe_after_title(); return r; }
static const PPPortInfo fe_8038F454 = { "fe_after_title", 0x8038F454u, "", 'v', 32, t_after, 'h' };
static PPRet t_attext(const PPArg *a) { RET0; r.i = (u32)fe_after_title_text(a[0].v.i); return r; }
static const PPPortInfo fe_803AE51C = { "fe_after_title_text", 0x803AE51Cu, "i", 'i', 32, t_attext, 'h' };
static PPRet t_row(const PPArg *a) { RET0; r.i = (u32)fe_menu_row_enabled((s32)a[0].v.i); return r; }
static PPRet t_seq(const PPArg *a) { RET0; (void)a; r.i = (u32)fe_menu_sequence(); return r; }
static PPRet t_menu(const PPArg *a) { RET0; (void)a; fe_main_menu(); return r; }
static const PPPortInfo fe_8038F744 = { "fe_menu_row_enabled", 0x8038F744u, "i", 'i', 32, t_row, 'h' };
static const PPPortInfo fe_8038F648 = { "fe_menu_sequence", 0x8038F648u, "", 'i', 32, t_seq, 'h' };
static const PPPortInfo fe_80390418 = { "fe_main_menu", 0x80390418u, "", 'v', 32, t_menu, 'h' };
static const PPPortInfo fe_8039A2A0 = { "fe_startup_screen", 0x8039A2A0u, "", 'v', 32, t_startup, 'h' };

extern const PPPortInfo fe_8038FFD8, fe_8038F79C, fe_803ADDA8, fe_803AE1C0;   /* boot_menu.c */
extern const PPPortInfo fe_8039842C, fe_80397FFC, fe_80394834, fe_80394564, fe_80394B00, fe_80397AD8,
    fe_80396FA0, fe_80395E24, fe_80396F44, fe_80396EE8, fe_803949CC, fe_803968C0, fe_80395E8C;   /* boot_players.c (+ 0x803968C0, 0x80395E8C) */
extern const PPPortInfo fe_80399D10, fe_803998C0, fe_803993EC, fe_80399394;   /* boot_mode.c */
const PPPortInfo *const boot_frontend_entries[] = { &fe_8039842C, &fe_80397FFC, &fe_80394834, &fe_80394564, &fe_80394B00, &fe_80397AD8,
    &fe_80396FA0, &fe_80395E24, &fe_80396F44, &fe_80396EE8, &fe_803949CC, &fe_803968C0, &fe_80395E8C, &fe_80399D10, &fe_803998C0, &fe_803993EC, &fe_80399394, &fe_8038F79C, &fe_8038FFD8, &fe_803ADDA8, &fe_803AE1C0, &fe_8038A400, &fe_8038F454, &fe_8038F648, &fe_8038F744, &fe_80390418, &fe_8039A2A0, &fe_803A6A28, &fe_803AE51C, &fe_803AF744, NULL };

void boot_frontend_install(void)
{
    for (int i = 0; boot_frontend_entries[i]; i++)
        boot_overlay_add_from(boot_frontend_entries[i], 1, "game/boot/boot_frontend.c boot_frontend_entries");
}
